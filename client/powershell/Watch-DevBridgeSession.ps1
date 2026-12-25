[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$GameRoot,
    [ValidateRange(0,2147483647)][int]$ProcessId = 0,
    [ValidateSet('Gothic2.exe','GothicStarter.exe','GothicStarter_mod.exe')][string]$Executable = 'Gothic2.exe',
    [ValidateRange(1,30)][int]$IntervalSeconds = 2,
    [ValidateRange(0,86400)][int]$DurationSeconds = 60,
    [ValidateRange(1,300)][int]$StartTimeoutSeconds = 0,
    [string]$OutputPath,
    [string[]]$LogPath = @(),
    [ValidateRange(1024,1048576)][int]$MaxLogBytes = 65536,
    [switch]$ProbeApi,
    [ValidateRange(1,300)][int]$ProbeIntervalSeconds = 10,
    [ValidateRange(1,30)][int]$ProbeTimeoutSeconds = 3,
    [switch]$Once
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'DevBridge.IpcPolicy.ps1')
function Convert-CimCreationDate($Value) {
    if ($null -eq $Value) { return $null }
    if ($Value -is [DateTime]) { return $Value.ToUniversalTime() }
    return ([Management.ManagementDateTimeConverter]::ToDateTime([string]$Value)).ToUniversalTime()
}
function Get-ApiObservation([string]$ExchangePath,[DateTime]$Timestamp) {
    $requestPath = Join-Path $ExchangePath 'request.json'
    $responsePath = Join-Path $ExchangePath 'response.json'
    $apiState = 'idle'
    $command = $null; $requestId = $null; $requestAge = $null; $deadlinePassed = $false
    $responseRelation = if (Test-Path -LiteralPath $responsePath -PathType Leaf) { 'unmatched_response' } else { 'missing' }
    $activityState = 'unknown'; $note = 'No active request was observed; API availability is not inferred from an idle exchange directory.'
    $request = $null; $response = $null
    if (Test-Path -LiteralPath $responsePath -PathType Leaf) {
        try { $response = Get-Content -LiteralPath $responsePath -Raw -Encoding UTF8 | ConvertFrom-Json } catch {}
    }
    if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
        try {
            $item = Get-Item -LiteralPath $requestPath
            $requestAge = [Math]::Round(($Timestamp - $item.LastWriteTimeUtc).TotalSeconds,3)
            $request = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
            $requestId = [string]$request.id
            $command = [string]$request.command
        } catch {
            $apiState = 'request_unreadable'
            $responseRelation = 'unknown'
            $note = 'An exchange request exists but could not be parsed.'
        }
        if ($request) {
            $responseId = if ($response) { [string]$response.id } else { $null }
            if ($responseId -and $responseId -eq $requestId) {
                $apiState = 'response_observed'
                $responseRelation = 'matching_request'
                $note = 'A response with the active request ID was observed.'
            } else {
                $responseRelation = if ($responseId) { 'different_request' } else { 'missing' }
                $deadline = 0L
                try { $deadline = [long]$request.expires_at_unix_ms } catch {}
                $nowUnixMs = ([DateTimeOffset]$Timestamp).ToUnixTimeMilliseconds()
                $deadlinePassed = $deadline -gt 0 -and $nowUnixMs -ge $deadline
                $cancelPath = Join-Path $ExchangePath ("cancel." + $requestId)
                if (Test-Path -LiteralPath $cancelPath -PathType Leaf) {
                    $apiState = 'cancellation_requested'
                    $note = 'A cancellation marker exists for the pending request; completion has not been confirmed.'
                } elseif ($deadlinePassed) {
                    $apiState = 'timeout_observed'
                    $note = 'The request deadline passed without a matching response. This indicates an API response timeout, not a confirmed game hang or crash.'
                } else {
                    $apiState = 'request_pending'
                    $note = 'The request is still within its deadline and has no matching response yet.'
                }
            }
        }
    }
    $activityResponse = $response
    if ($response -and $response.last_operation -and $response.last_operation.status -eq 'loading') {
        $activityState = 'loading_or_transition_observed'
    } elseif ($response -and (($response.loading_or_saving -eq $true) -or ($response.world_transition -eq $true))) {
        $activityState = 'loading_or_transition_observed'
    } elseif ($response -and $response.PSObject.Properties.Name -contains 'world_ready' -and $response.world_ready -eq $false) {
        $activityState = 'world_not_ready_observed'
    } elseif ($apiState -eq 'timeout_observed' -and $command -eq 'save_load') {
        $activityState = 'loading_or_transition_possible'
        $note += ' The timed-out command was save_load, so loading or a world transition may be involved.'
    } elseif ($response -and $response.command -eq 'save_load' -and $response.status -eq 'loading') {
        $activityState = 'loading_or_transition_observed'
    }
    [pscustomobject]@{
        api_request_state=$apiState; api_command=$command; api_request_id=$requestId
        api_request_age_seconds=$requestAge; api_deadline_passed=$deadlinePassed
        api_response_relation=$responseRelation; game_activity_state=$activityState; api_note=$note
    }
}
function Invoke-ApiProbe([string]$ExchangePath,[int]$TimeoutSeconds) {
    $requestPath = Join-Path $ExchangePath 'request.json'
    $responsePath = Join-Path $ExchangePath 'response.json'
    $lockPath = Join-Path $ExchangePath 'client.lock'
    $requestId = [Guid]::NewGuid().ToString('N')
    $tempPath = Join-Path $ExchangePath ("request." + $requestId + '.tmp')
    $cancelPath = Join-Path $ExchangePath ("cancel." + $requestId)
    $started = [DateTime]::UtcNow
    $deadline = $started.AddSeconds($TimeoutSeconds)
    $deadlineUnixMs = ([DateTimeOffset]$deadline).ToUnixTimeMilliseconds()
    $lockStream = $null
    $ownsLock = $false
    $ownsRequest = $false
    $responseRelation = if (Test-Path -LiteralPath $responsePath -PathType Leaf) { 'different_request' } else { 'missing' }
    $state = 'probe_error'
    $ok = $null
    $pluginVersion = $null
    $worldReady = $null
    $note = 'The API probe did not complete.'
    try {
        if ((Test-Path -LiteralPath $requestPath -PathType Leaf) -or (Test-Path -LiteralPath $lockPath -PathType Leaf)) {
            return [pscustomobject]@{ api_probe_state='busy'; api_probe_request_id=$null; api_probe_response_relation='not_attempted'; api_probe_ok=$null; api_probe_plugin_version=$null; api_probe_world_ready=$null; api_probe_elapsed_ms=0; api_probe_note='An existing API request or client lock was preserved; no probe was sent.' }
        }
        try {
            $lockStream = [IO.File]::Open($lockPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
            $ownsLock = $true
            $lockBytes = [Text.Encoding]::ASCII.GetBytes($requestId)
            $lockStream.Write($lockBytes,0,$lockBytes.Length)
            $lockStream.Dispose(); $lockStream = $null
        } catch {
            $state = 'busy'
            $responseRelation = 'not_attempted'
            $note = 'Another client acquired the API lock; no probe was sent.'
            return [pscustomobject]@{ api_probe_state=$state; api_probe_request_id=$null; api_probe_response_relation=$responseRelation; api_probe_ok=$null; api_probe_plugin_version=$null; api_probe_world_ready=$null; api_probe_elapsed_ms=0; api_probe_note=$note }
        }
        if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
            $state = 'busy'
            $responseRelation = 'not_attempted'
            $note = 'A request appeared before the API probe could publish; it was preserved.'
            return [pscustomobject]@{ api_probe_state=$state; api_probe_request_id=$null; api_probe_response_relation=$responseRelation; api_probe_ok=$null; api_probe_plugin_version=$null; api_probe_world_ready=$null; api_probe_elapsed_ms=0; api_probe_note=$note }
        }
        $request = [ordered]@{ command='ping'; id=$requestId; protocol_version=1; expires_at_unix_ms=$deadlineUnixMs }
        [IO.File]::WriteAllText($tempPath,($request | ConvertTo-Json -Compress -Depth 4),[Text.UTF8Encoding]::new($false))
        try { [IO.File]::Move($tempPath,$requestPath); $ownsRequest = $true }
        catch {
            $state = 'busy'
            $responseRelation = 'not_attempted'
            $note = 'Another client published an API request first; the existing request was preserved.'
            return [pscustomobject]@{ api_probe_state=$state; api_probe_request_id=$null; api_probe_response_relation=$responseRelation; api_probe_ok=$null; api_probe_plugin_version=$null; api_probe_world_ready=$null; api_probe_elapsed_ms=0; api_probe_note=$note }
        }
        $cancelSent = $false
        $responseGraceDeadline = $deadline.AddSeconds($DevBridgeProbeGraceSeconds)
        while ([DateTime]::UtcNow -lt $responseGraceDeadline) {
            if (Test-Path -LiteralPath $responsePath -PathType Leaf) {
                try {
                    $response = Get-Content -LiteralPath $responsePath -Raw -Encoding UTF8 | ConvertFrom-Json
                    if ([string]$response.id -eq $requestId) {
                        $state = if ($response.ok -eq $true) { 'response_observed' } else { 'response_error' }
                        $responseRelation = 'matching_request'
                        $ok = [bool]$response.ok
                        $pluginVersion = [string]$response.plugin_version
                        if ($response.PSObject.Properties.Name -contains 'world_ready') { $worldReady = [bool]$response.world_ready }
                        $note = if ($ok) { 'A ping response with the probe request ID was observed; this confirms API response, not overall game health.' } else { 'A ping response matched the probe request ID but returned an API error.' }
                        break
                    }
                } catch {}
            }
            if (-not $cancelSent -and [DateTime]::UtcNow -ge $deadline) {
                if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
                    try {
                        $pending = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
                        if ([string]$pending.id -eq $requestId) {
                            [IO.File]::WriteAllText($cancelPath,'',[Text.UTF8Encoding]::new($false))
                            $cancelSent = $true
                        }
                    } catch {}
                } else { $cancelSent = $true }
            }
            Start-Sleep -Milliseconds 100
        }
        if ($state -eq 'probe_error') {
            $state = 'timeout_observed'
            $note = 'The ping deadline and cancellation grace period passed without a matching response. This is an API timeout, not a confirmed game hang or crash.'
            if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
                try {
                    $pending = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
                    if ([string]$pending.id -eq $requestId) { $note += ' The probe request and cancellation marker were preserved for the plugin to resolve.' }
                } catch {}
            }
        }
    } catch {
        $state = 'probe_error'
        $note = $_.Exception.Message
    } finally {
        if ($lockStream) { $lockStream.Dispose() }
        if (Test-Path -LiteralPath $tempPath -PathType Leaf) { Remove-Item -LiteralPath $tempPath -Force -ErrorAction SilentlyContinue }
        if ($ownsRequest -and $state -in @('response_observed','response_error') -and (Test-Path -LiteralPath $requestPath -PathType Leaf)) {
            try {
                $pending = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
                if ([string]$pending.id -eq $requestId) { Remove-Item -LiteralPath $requestPath -Force }
            } catch {}
        }
        $pendingProbe = $false
        if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
            try {
                $pending = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
                $pendingProbe = [string]$pending.id -eq $requestId
            } catch {}
        }
        if (-not $pendingProbe -and (Test-Path -LiteralPath $cancelPath -PathType Leaf)) { Remove-Item -LiteralPath $cancelPath -Force -ErrorAction SilentlyContinue }
        if ($ownsLock -and (Test-Path -LiteralPath $lockPath -PathType Leaf)) {
            try {
                if ((Get-Content -LiteralPath $lockPath -Raw -Encoding ASCII) -eq $requestId) { Remove-Item -LiteralPath $lockPath -Force }
            } catch {}
        }
    }
    [pscustomobject]@{
        api_probe_state=$state; api_probe_request_id=if($state -in @('response_observed','response_error','timeout_observed')){$requestId}else{$null}
        api_probe_response_relation=$responseRelation; api_probe_ok=$ok; api_probe_plugin_version=$pluginVersion
        api_probe_world_ready=$worldReady; api_probe_elapsed_ms=[Math]::Round(([DateTime]::UtcNow - $started).TotalMilliseconds,0)
        api_probe_note=$note
    }
}
function Clear-OwnedProbeAfterProcessExit([string]$ExchangePath,[string]$ExpectedPath,[string]$Executable,[int]$ProcessId,$Rows,[Collections.Generic.HashSet[string]]$OwnedProbeIds) {
    $result = [pscustomobject]@{state='not_needed';request_id=$null;note='No outstanding timed-out probe owned by this watcher was found.'}
    if (-not $Rows -or $Rows[$Rows.Count - 1].state -ne 'exit_observed' -or
        [int]$Rows[$Rows.Count - 1].process_id -ne $ProcessId -or
        -not ([string]$Rows[$Rows.Count - 1].executable_path).Equals($ExpectedPath,[StringComparison]::OrdinalIgnoreCase)) {
        return [pscustomobject]@{state='not_applicable';request_id=$null;note='The selected process exit was not confirmed for the monitored PID and executable path.'}
    }
    if ($OwnedProbeIds.Count -eq 0) { return $result }

    $liveMatches = @(Get-CimInstance Win32_Process -Filter "Name='$Executable'" -ErrorAction SilentlyContinue |
        Where-Object { $_.ExecutablePath -and [IO.Path]::GetFullPath($_.ExecutablePath).Equals($ExpectedPath,[StringComparison]::OrdinalIgnoreCase) })
    if ($liveMatches.Count -gt 0) {
        return [pscustomobject]@{state='preserved_process_still_running';request_id=$null;note='Another process with the monitored executable path is still running; exchange files were preserved.'}
    }

    $requestPath = Join-Path $ExchangePath 'request.json'
    $lockPath = Join-Path $ExchangePath 'client.lock'
    $requestId = $null
    if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
        try {
            $currentRequest = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
            $requestId = [string]$currentRequest.id
        } catch {
            return [pscustomobject]@{state='preserved_unreadable_request';request_id=$null;note='The request could not be parsed after process exit; it was preserved.'}
        }
        if ([string]::IsNullOrWhiteSpace($requestId) -or -not $OwnedProbeIds.Contains($requestId)) {
            return [pscustomobject]@{state='preserved_unowned_request';request_id=$requestId;note='The pending request does not match a timed-out probe ID created by this watcher; it was preserved.'}
        }
    } else {
        foreach ($ownedId in $OwnedProbeIds) {
            if (Test-Path -LiteralPath (Join-Path $ExchangePath ("cancel." + $ownedId)) -PathType Leaf) { $requestId = $ownedId; break }
        }
        if (-not $requestId) { return $result }
    }

    $lockToken = [Guid]::NewGuid().ToString('N')
    $lockStream = $null
    $ownsLock = $false
    try {
        try {
            $lockStream = [IO.File]::Open($lockPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
            $ownsLock = $true
            $lockBytes = [Text.Encoding]::ASCII.GetBytes($lockToken)
            $lockStream.Write($lockBytes,0,$lockBytes.Length)
            $lockStream.Dispose(); $lockStream = $null
        } catch {
            return [pscustomobject]@{state='preserved_busy_exchange';request_id=$requestId;note='A client lock prevented safe cleanup; exchange files were preserved.'}
        }

        $liveMatches = @(Get-CimInstance Win32_Process -Filter "Name='$Executable'" -ErrorAction SilentlyContinue |
            Where-Object { $_.ExecutablePath -and [IO.Path]::GetFullPath($_.ExecutablePath).Equals($ExpectedPath,[StringComparison]::OrdinalIgnoreCase) })
        if ($liveMatches.Count -gt 0) {
            return [pscustomobject]@{state='preserved_process_still_running';request_id=$requestId;note='A process with the monitored executable path started before cleanup; exchange files were preserved.'}
        }

        if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
            try { $currentRequest = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json }
            catch { return [pscustomobject]@{state='preserved_unreadable_request';request_id=$requestId;note='The request changed or became unreadable during cleanup; it was preserved.'} }
            if ([string]$currentRequest.id -ne $requestId -or -not $OwnedProbeIds.Contains([string]$currentRequest.id)) {
                return [pscustomobject]@{state='preserved_unowned_request';request_id=[string]$currentRequest.id;note='The request changed before cleanup and no longer matches an owned probe; it was preserved.'}
            }
            $deadlineUnixMs = 0L
            try { $deadlineUnixMs = [long]$currentRequest.expires_at_unix_ms } catch {}
            $cancelPath = Join-Path $ExchangePath ("cancel." + $requestId)
            if ([string]$currentRequest.command -ne 'ping' -or [int]$currentRequest.protocol_version -ne 1 -or
                $deadlineUnixMs -le 0 -or $deadlineUnixMs -gt [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()) {
                return [pscustomobject]@{state='preserved_not_expired_probe';request_id=$requestId;note='The request is not an expired protocol-v1 ping owned by this watcher; it was preserved.'}
            }
            Remove-Item -LiteralPath $requestPath -Force
            if (Test-Path -LiteralPath $cancelPath -PathType Leaf) { Remove-Item -LiteralPath $cancelPath -Force }
            return [pscustomobject]@{state='removed_owned_expired_probe';request_id=$requestId;note='The selected process exited; the watcher removed only its matching expired ping request and any matching cancellation marker.'}
        }

        $cancelPath = Join-Path $ExchangePath ("cancel." + $requestId)
        if (Test-Path -LiteralPath $cancelPath -PathType Leaf) {
            Remove-Item -LiteralPath $cancelPath -Force
            return [pscustomobject]@{state='removed_owned_cancel_marker';request_id=$requestId;note='The selected process exited and the owned request was already absent; its matching cancellation marker was removed.'}
        }
        return $result
    } catch {
        return [pscustomobject]@{state='cleanup_error';request_id=$requestId;note=$_.Exception.Message}
    } finally {
        if ($lockStream) { $lockStream.Dispose() }
        if ($ownsLock -and (Test-Path -LiteralPath $lockPath -PathType Leaf)) {
            try { if ((Get-Content -LiteralPath $lockPath -Raw -Encoding ASCII) -eq $lockToken) { Remove-Item -LiteralPath $lockPath -Force } } catch {}
        }
    }
}
function Add-ApiProbeFields([pscustomobject]$Row,$Probe) {
    foreach ($name in @('api_probe_state','api_probe_request_id','api_probe_response_relation','api_probe_ok','api_probe_plugin_version','api_probe_world_ready','api_probe_elapsed_ms','api_probe_note')) {
        $value = if ($null -ne $Probe -and $Probe.PSObject.Properties.Name -contains $name) { $Probe.$name } else { $null }
        $Row | Add-Member -NotePropertyName $name -NotePropertyValue $value
    }
}
# Reports the complete lines that appeared since the previous call. A line that the game is still
# writing waits for the next call; -Final reports it, because no later call will.
function Get-ExternalLogFindings([string[]]$Paths,[hashtable]$Offsets,[int]$MaxBytes,[switch]$Final) {
    $findings = [Collections.Generic.List[object]]::new()
    foreach ($path in $Paths) {
        if ([string]::IsNullOrWhiteSpace($path)) { continue }
        try {
            $fullPath = [IO.Path]::GetFullPath($path)
            if (-not (Test-Path -LiteralPath $fullPath -PathType Leaf)) {
                $findings.Add([pscustomobject]@{ source_path=$fullPath; category='log_unavailable'; text='Log file does not exist.' })
                continue
            }
            $stream = [IO.File]::Open($fullPath,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete)
            try {
                # The file can grow while it is read. Exactly the bytes counted here are read and skipped later.
                $length = $stream.Length
                $offset = 0L
                if ($Offsets.ContainsKey($fullPath)) { $offset = [long]$Offsets[$fullPath] }
                if ($length -lt $offset) { $offset = 0L }
                if (($length - $offset) -gt $MaxBytes) { $offset = $length - $MaxBytes }
                $buffer = [byte[]]::new([int]($length - $offset))
                $stream.Position = $offset
                $count = 0
                while ($count -lt $buffer.Length) {
                    $read = $stream.Read($buffer,$count,$buffer.Length - $count)
                    if ($read -le 0) { break }
                    $count += $read
                }
            } finally { $stream.Dispose() }
            if (-not $Final -and $count -lt $MaxBytes) {
                $lineEnd = if ($count) { [Array]::LastIndexOf($buffer,[byte]10,$count - 1) } else { -1 }
                $count = $lineEnd + 1
            }
            $Offsets[$fullPath] = $offset + $count
            if (-not $count) { continue }
            $lines = [Text.Encoding]::UTF8.GetString($buffer,0,$count).TrimStart([char]0xFEFF) -split '\r?\n'
            foreach ($line in $lines) {
                $trimmed = ([string]$line).Trim()
                if (-not $trimmed) { continue }
                if ($trimmed -match '(?i)\b(fatal|exception|crash|access violation|unhandled|error)\b') {
                    if ($trimmed.Length -gt 500) { $trimmed = $trimmed.Substring(0,500) }
                    $findings.Add([pscustomobject]@{ source_path=$fullPath; category='possible_error'; text=$trimmed })
                } elseif ($trimmed -match '(?i)\b(loading|world transition|saving)\b') {
                    if ($trimmed.Length -gt 500) { $trimmed = $trimmed.Substring(0,500) }
                    $findings.Add([pscustomobject]@{ source_path=$fullPath; category='loading_or_transition_hint'; text=$trimmed })
                }
            }
        } catch {
            $findings.Add([pscustomobject]@{ source_path=[string]$path; category='log_unreadable'; text=$_.Exception.Message })
        }
    }
    @($findings | Select-Object -Last 10)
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
    $logOffsets = @{}
    $ownedProbeIds = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $nextProbeAt = [DateTime]::MinValue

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
        $timestamp = [DateTime]::UtcNow
        $api = Get-ApiObservation $exchangePath $timestamp
        $logs = Get-ExternalLogFindings $LogPath $logOffsets $MaxLogBytes -Final
        $row = [pscustomobject]@{ timestamp_utc=$timestamp.ToString('o'); state='not_running'; process_id=$null; executable_path=$expectedPath; started_utc=$null; cpu_seconds=$null; working_set_bytes=$null; private_bytes=$null; thread_count=$null; handle_count=$null; responding=$null; plugin_marker_age_seconds=$null; plugin_marker_pid=$null; plugin_marker_relation=$null; plugin_version=$null; plugin_world_ready=$null; plugin_config_valid=$null; api_request_state=$api.api_request_state; api_command=$api.api_command; api_request_id=$api.api_request_id; api_request_age_seconds=$api.api_request_age_seconds; api_deadline_passed=$api.api_deadline_passed; api_response_relation=$api.api_response_relation; game_activity_state=$api.game_activity_state; api_note=$api.api_note; external_log_findings=$logs; note='No process with the selected executable path was observed before the start deadline; no restart was attempted.' }
        Add-ApiProbeFields $row $null
        $rows.Add($row)
    } else {
        $identityStart = Convert-CimCreationDate $identity.CreationDate
        do {
            $timestamp = [DateTime]::UtcNow
            $current = Get-CimInstance Win32_Process -Filter "ProcessId=$($identity.ProcessId)" -ErrorAction SilentlyContinue
            if ($null -eq $current) {
                $rows.Add([pscustomobject]@{ timestamp_utc=$timestamp.ToString('o'); state='exit_observed'; process_id=[int]$identity.ProcessId; executable_path=$expectedPath; started_utc=if($identityStart){$identityStart.ToString('o')}else{$null}; cpu_seconds=$null; working_set_bytes=$null; private_bytes=$null; thread_count=$null; handle_count=$null; responding=$null; plugin_marker_age_seconds=$null; plugin_marker_pid=$null; plugin_marker_relation=$null; plugin_version=$null; plugin_world_ready=$null; plugin_config_valid=$null; external_log_findings=@(Get-ExternalLogFindings $LogPath $logOffsets $MaxLogBytes -Final); note='The selected PID disappeared. This observation does not determine whether the process exited normally or crashed.' })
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
            $api = Get-ApiObservation $exchangePath $timestamp
            $logs = Get-ExternalLogFindings $LogPath $logOffsets $MaxLogBytes -Final:($Once -or $timestamp -ge $endTime)
            $probe = $null
            if ($ProbeApi -and $timestamp -ge $nextProbeAt) {
                $probe = Invoke-ApiProbe $exchangePath $ProbeTimeoutSeconds
                if ($probe.api_probe_state -eq 'timeout_observed' -and -not [string]::IsNullOrWhiteSpace([string]$probe.api_probe_request_id)) {
                    [void]$ownedProbeIds.Add([string]$probe.api_probe_request_id)
                }
                $nextProbeAt = [DateTime]::UtcNow.AddSeconds($ProbeIntervalSeconds)
            }
            $row = [pscustomobject]@{ timestamp_utc=$timestamp.ToString('o'); state=$state; process_id=[int]$identity.ProcessId; executable_path=$expectedPath; started_utc=if($identityStart){$identityStart.ToString('o')}else{$null}; cpu_seconds=$cpu; working_set_bytes=$working; private_bytes=$private; thread_count=$threads; handle_count=$handles; responding=$responding; plugin_marker_age_seconds=$markerAge; plugin_marker_pid=$markerPid; plugin_marker_relation=$markerRelation; plugin_version=$markerVersion; plugin_world_ready=$markerWorldReady; plugin_config_valid=$markerConfigValid; api_request_state=$api.api_request_state; api_command=$api.api_command; api_request_id=$api.api_request_id; api_request_age_seconds=$api.api_request_age_seconds; api_deadline_passed=$api.api_deadline_passed; api_response_relation=$api.api_response_relation; game_activity_state=$api.game_activity_state; api_note=$api.api_note; external_log_findings=$logs; note=if($responding -eq $false){'A Windows window responsiveness check failed; this alone does not establish that the full game process is hung.'}else{'Observation only. The plugin file is a startup marker, not a periodic heartbeat. No process termination or restart is performed.'} }
            Add-ApiProbeFields $row $probe
            $rows.Add($row)
            if ($Once -or $timestamp -ge $endTime) { break }
            Start-Sleep -Seconds $IntervalSeconds
        } while ($true)
    }

    if ($rows.Count -gt 0 -and $rows[$rows.Count - 1].state -eq 'exit_observed') {
        $cleanup = Clear-OwnedProbeAfterProcessExit $exchangePath $expectedPath $Executable ([int]$identity.ProcessId) $rows.ToArray() $ownedProbeIds
        $exitRow = $rows[$rows.Count - 1]
        $exitRow | Add-Member -NotePropertyName api_probe_cleanup_state -NotePropertyValue $cleanup.state
        $exitRow | Add-Member -NotePropertyName api_probe_cleanup_request_id -NotePropertyValue $cleanup.request_id
        $exitRow | Add-Member -NotePropertyName api_probe_cleanup_note -NotePropertyValue $cleanup.note
    }

    if ($OutputPath) {
        $outputFull = [IO.Path]::GetFullPath($OutputPath); $parent = Split-Path -Parent $outputFull
        if ($parent -and -not(Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
        $json = ConvertTo-Json -InputObject $rows.ToArray() -Depth 10
        [IO.File]::WriteAllText($outputFull,$json,[Text.UTF8Encoding]::new($false))
    }
    $rows | Select-Object timestamp_utc,state,process_id,executable_path,started_utc,cpu_seconds,working_set_bytes,private_bytes,thread_count,handle_count,responding,plugin_marker_age_seconds,plugin_marker_pid,plugin_marker_relation,plugin_version,plugin_world_ready,plugin_config_valid,api_request_state,api_command,api_request_id,api_request_age_seconds,api_deadline_passed,api_response_relation,game_activity_state,api_note,api_probe_state,api_probe_request_id,api_probe_response_relation,api_probe_ok,api_probe_plugin_version,api_probe_world_ready,api_probe_elapsed_ms,api_probe_note,api_probe_cleanup_state,api_probe_cleanup_request_id,api_probe_cleanup_note,external_log_findings,note | ConvertTo-Json -Compress -Depth 8
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
