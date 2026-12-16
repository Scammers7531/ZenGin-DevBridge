[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$GameRoot,
    [string]$ExpectedPluginVersion = '0.4.0',
    [ValidateRange(5,120)][int]$TimeoutSeconds = 20,
    [ValidateRange(100,30000)][int]$MoveDurationMs = 800,
    [switch]$IncludeDeadlineProbe
)

$ErrorActionPreference = 'Stop'
$GameRoot = [IO.Path]::GetFullPath($GameRoot)
& (Join-Path $PSScriptRoot '..\scripts\Assert-DevBridgeDiskSpace.ps1') `
    -Path @($PSScriptRoot, [IO.Path]::GetTempPath(), $GameRoot) -Operation 'runtime test'
& (Join-Path $PSScriptRoot '..\scripts\Backup-DevBridgeTestState.ps1') `
    -GameRoot $GameRoot -Label 'player-control'
$client = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\client\powershell\Query-DevBridge.ps1'))
$configPath = Join-Path $GameRoot 'ZenGinDevBridge.config.json'
if (-not (Test-Path -LiteralPath $client -PathType Leaf)) { throw "Client not found: $client" }
if (-not (Test-Path -LiteralPath $configPath -PathType Leaf)) { throw "Local configuration not found: $configPath" }

$config = Get-Content -LiteralPath $configPath -Raw -Encoding UTF8 | ConvertFrom-Json
if ($config.allow_player_control -ne $true) {
    throw 'This test requires allow_player_control:true in the isolated testbed configuration.'
}

$powerShell = (Get-Command pwsh -ErrorAction Stop).Source

function Invoke-Bridge(
    [string]$Command,
    [System.Collections.IDictionary]$Payload = @{}
) {
    $start = [Diagnostics.ProcessStartInfo]::new($powerShell)
    $start.UseShellExecute = $false
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    foreach ($argument in @('-NoProfile', '-File', $client, '-GameRoot', $GameRoot,
        '-Command', $Command, '-TimeoutSeconds', "$TimeoutSeconds")) {
        [void]$start.ArgumentList.Add($argument)
    }
    if ($Payload.Count -gt 0) {
        $payloadJson = ConvertTo-Json -InputObject $Payload -Compress -Depth 8
        [void]$start.ArgumentList.Add('-PayloadJson')
        [void]$start.ArgumentList.Add($payloadJson)
    }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $start
    [void]$process.Start()
    $stdout = $process.StandardOutput.ReadToEndAsync()
    $stderr = $process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(($TimeoutSeconds + 10) * 1000)) {
        $process.Kill($true)
        throw "$Command client subprocess exceeded its safety timeout."
    }
    try { $response = $stdout.Result | ConvertFrom-Json } catch {
        throw "$Command returned no valid JSON. $($stderr.Result) $($stdout.Result)"
    }
    if ($process.ExitCode -ne 0 -or -not $response.ok) {
        throw "$Command failed: $($response.error_code) $($response.error) $($stderr.Result)"
    }
    return $response
}

function Assert-True([bool]$Value, [string]$Message) {
    if (-not $Value) { throw $Message }
}

function Invoke-CancelledMovement([string]$Direction, [int]$DurationMs = 100) {
    $exchangeName = if ($config.exchange_directory -is [string] -and -not [string]::IsNullOrWhiteSpace($config.exchange_directory)) {
        [string]$config.exchange_directory
    } else { 'ZenGinDevBridge' }
    if ($exchangeName -match '[/\\:]' -or $exchangeName -in @('.', '..')) {
        throw 'The testbed exchange directory must be a single local directory name.'
    }
    $exchange = Join-Path $GameRoot $exchangeName
    $requestPath = Join-Path $exchange 'request.json'
    $lockPath = Join-Path $exchange 'client.lock'
    if ((Test-Path -LiteralPath $requestPath) -or (Test-Path -LiteralPath $lockPath)) {
        throw 'The isolated exchange already contains a request or client lock; preserving it.'
    }
    $responsePath = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-player-control-cancel-{0}.json" -f [Guid]::NewGuid().ToString('N'))
    $start = [Diagnostics.ProcessStartInfo]::new($powerShell)
    $start.UseShellExecute = $false
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    $payload = ConvertTo-Json -InputObject ([ordered]@{direction=$Direction;duration_ms=$DurationMs}) -Compress -Depth 8
    foreach ($argument in @('-NoProfile','-File',$client,'-GameRoot',$GameRoot,'-Command','player_move',
        '-TimeoutSeconds',"$TimeoutSeconds",'-SaveJsonPath',$responsePath,'-PayloadJson',$payload)) {
        [void]$start.ArgumentList.Add($argument)
    }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $start
    [void]$process.Start()
    $clientCim = Get-CimInstance Win32_Process -Filter "ProcessId=$($process.Id)" -ErrorAction SilentlyContinue
    if (-not $clientCim -or -not $clientCim.ExecutablePath -or
        -not $clientCim.ExecutablePath.Equals($powerShell,[StringComparison]::OrdinalIgnoreCase) -or
        -not $clientCim.CommandLine.Contains($client,[StringComparison]::OrdinalIgnoreCase)) {
        throw 'The cancellation helper process identity did not match the local PowerShell client.'
    }
    $stdoutTask = $process.StandardOutput.ReadToEndAsync()
    $stderrTask = $process.StandardError.ReadToEndAsync()
    $requestId = $null
    $cancelPath = $null
    try {
        $publishDeadline = [DateTime]::UtcNow.AddSeconds(10)
        $request = $null
        while ([DateTime]::UtcNow -lt $publishDeadline) {
            if ($process.HasExited) { throw "Movement client exited before publishing the request: $($stderrTask.GetAwaiter().GetResult())" }
            if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
                try { $request = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json } catch { $request = $null }
                if ($request -and $request.command -eq 'player_move' -and -not [string]::IsNullOrWhiteSpace([string]$request.id)) { break }
                if ($request) { throw 'An unexpected request occupied the exchange; preserving it.' }
            }
            Start-Sleep -Milliseconds 25
        }
        if (-not $request -or $request.command -ne 'player_move') { throw 'The movement client did not publish its request in time.' }
        $requestId = [string]$request.id
        $cancelPath = Join-Path $exchange ("cancel." + $requestId)
        if ([long]$request.expires_at_unix_ms -le ([DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds() + 5000)) {
            throw 'The request does not have enough remaining time for controlled cancellation.'
        }
        Start-Sleep -Milliseconds 275
        $liveRequest = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ([string]$liveRequest.id -ne $requestId -or $liveRequest.command -ne 'player_move') {
            throw 'The request changed before cancellation; no other request was touched.'
        }
        [IO.File]::WriteAllText($cancelPath,'',[Text.UTF8Encoding]::new($false))
        if (-not $process.WaitForExit(12000)) { throw 'The movement client did not return after controlled cancellation.' }
        $stdout = $stdoutTask.GetAwaiter().GetResult()
        $stderr = $stderrTask.GetAwaiter().GetResult()
        if (-not (Test-Path -LiteralPath $responsePath -PathType Leaf)) {
            throw "The movement client wrote no cancellation response: $stderr $stdout"
        }
        $response = Get-Content -LiteralPath $responsePath -Raw -Encoding UTF8 | ConvertFrom-Json
        Assert-True ($process.ExitCode -eq 2 -and $response.ok -eq $false -and $response.error_code -eq 'cancelled') `
            "Expected a cancelled response; exit=$($process.ExitCode), code=$($response.error_code)."
        Assert-True ($response.input_released -eq $true) 'Cancelled movement did not release input.'
        Assert-True ($response.position_settled -is [bool]) 'Cancelled movement omitted settlement status.'
        Assert-True ($response.settlement_ms -ge 0 -and $response.settlement_ms -le 1200) 'Cancelled movement reported an invalid settlement duration.'
        if ((Test-Path -LiteralPath $requestPath) -or (Test-Path -LiteralPath $lockPath)) {
            throw 'The client left its request or exchange lock after cancellation.'
        }
        return [pscustomobject]@{
            error_code = $response.error_code
            duration_ms = $DurationMs
            settlement_ms = $response.settlement_ms
            position_settled = $response.position_settled
            distance_moved = $response.distance_moved
            input_released = $response.input_released
        }
    } finally {
        if ($requestId -and (Test-Path -LiteralPath $requestPath -PathType Leaf) -and $cancelPath -and -not (Test-Path -LiteralPath $cancelPath)) {
            try {
                $remaining = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
                if ([string]$remaining.id -eq $requestId) {
                    [IO.File]::WriteAllText($cancelPath,'',[Text.UTF8Encoding]::new($false))
                    [void]$process.WaitForExit(3000)
                }
            } catch {}
        }
        if (-not $process.HasExited) {
            $liveHelper = Get-CimInstance Win32_Process -Filter "ProcessId=$($process.Id)" -ErrorAction SilentlyContinue
            if ($liveHelper -and $liveHelper.ExecutablePath -and
                $liveHelper.ExecutablePath.Equals($powerShell,[StringComparison]::OrdinalIgnoreCase) -and
                $liveHelper.CommandLine.Contains($client,[StringComparison]::OrdinalIgnoreCase)) {
                $process.Kill($true)
            }
        }
        $process.Dispose()
        Remove-Item -LiteralPath $responsePath -Force -ErrorAction SilentlyContinue
    }
}

function Invoke-DeadlineDuringSettlement([string]$Direction, [int]$DurationMs = 450, [int]$RequestLifetimeMs = 550) {
    $exchangeName = if ($config.exchange_directory -is [string] -and -not [string]::IsNullOrWhiteSpace($config.exchange_directory)) {
        [string]$config.exchange_directory
    } else { 'ZenGinDevBridge' }
    if ($exchangeName -match '[/\\:]' -or $exchangeName -in @('.', '..')) {
        throw 'The testbed exchange directory must be a single local directory name.'
    }
    $exchange = Join-Path $GameRoot $exchangeName
    $requestPath = Join-Path $exchange 'request.json'
    $lockPath = Join-Path $exchange 'client.lock'
    $responsePath = Join-Path $exchange 'response.json'
    if ((Test-Path -LiteralPath $requestPath) -or (Test-Path -LiteralPath $lockPath)) {
        throw 'The isolated exchange already contains a request or client lock; preserving it.'
    }

    $requestId = [Guid]::NewGuid().ToString('N')
    $cancelPath = Join-Path $exchange ("cancel." + $requestId)
    $tempPath = Join-Path $exchange ("request." + $requestId + '.tmp')
    if ((Test-Path -LiteralPath $cancelPath) -or (Test-Path -LiteralPath $tempPath)) {
        throw 'A generated deadline-probe artifact already exists; preserving it.'
    }
    $lockStream = $null
    $lockOwned = $false
    $requestPublished = $false
    $cancelOwned = $false
    $response = $null
    try {
        $lockStream = [IO.File]::Open($lockPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
        $lockOwned = $true
        $idBytes = [Text.Encoding]::ASCII.GetBytes($requestId)
        $lockStream.Write($idBytes,0,$idBytes.Length)
        $lockStream.Dispose()
        $lockStream = $null

        $request = [ordered]@{
            command = 'player_move'
            id = $requestId
            protocol_version = 1
            expires_at_unix_ms = ([DateTimeOffset]::UtcNow.AddMilliseconds($RequestLifetimeMs)).ToUnixTimeMilliseconds()
            direction = $Direction
            duration_ms = $DurationMs
        }
        [IO.File]::WriteAllText($tempPath,($request | ConvertTo-Json -Compress -Depth 8),[Text.UTF8Encoding]::new($false))
        [IO.File]::Move($tempPath,$requestPath)
        $requestPublished = $true

        $deadline = [DateTime]::UtcNow.AddSeconds(5)
        $response = $null
        while ([DateTime]::UtcNow -lt $deadline) {
            if (Test-Path -LiteralPath $responsePath -PathType Leaf) {
                try {
                    $candidate = Get-Content -LiteralPath $responsePath -Raw -Encoding UTF8 | ConvertFrom-Json
                    if ($candidate.id -eq $requestId) { $response = $candidate; break }
                } catch {}
            }
            Start-Sleep -Milliseconds 25
        }
        if (-not $response) {
            if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
                try {
                    $pending = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
                    if ($pending.id -eq $requestId) {
                        [IO.File]::WriteAllText($cancelPath,'',[Text.UTF8Encoding]::new($false))
                        $cancelOwned = $true
                        $cancelDeadline = [DateTime]::UtcNow.AddSeconds(3)
                        while ([DateTime]::UtcNow -lt $cancelDeadline) {
                            if (Test-Path -LiteralPath $responsePath -PathType Leaf) {
                                try {
                                    $candidate = Get-Content -LiteralPath $responsePath -Raw -Encoding UTF8 | ConvertFrom-Json
                                    if ($candidate.id -eq $requestId) { $response = $candidate; break }
                                } catch {}
                            }
                            Start-Sleep -Milliseconds 25
                        }
                    }
                } catch {}
            }
        }
        if (-not $response) { throw 'The deadline probe produced no matching response; its owned request was cancelled and preserved for cleanup.' }
        Assert-True ($response.ok -eq $false -and $response.error_code -eq 'movement_timeout' -and $response.reason -eq 'movement_timeout') `
            "Expected movement_timeout from the request deadline; ok=$($response.ok), reason=$($response.reason), code=$($response.error_code)."
        Assert-True ($response.input_released -eq $true) 'Deadline-expired movement did not release input.'
        Assert-True ($response.settlement_ms -gt 0 -and $response.settlement_ms -lt 1200) `
            'The request deadline did not expire inside the bounded post-input settlement window.'
        if (Test-Path -LiteralPath $requestPath -PathType Leaf) {
            $remaining = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
            if ($remaining.id -ne $requestId) { throw 'The exchange request changed; preserving the unowned request.' }
            Remove-Item -LiteralPath $requestPath -Force
            $requestPublished = $false
        }
        if (Test-Path -LiteralPath $lockPath -PathType Leaf) {
            if ([IO.File]::ReadAllText($lockPath,[Text.Encoding]::ASCII) -ne $requestId) {
                throw 'The exchange lock changed; preserving the unowned lock.'
            }
            Remove-Item -LiteralPath $lockPath -Force
            $lockOwned = $false
        }
        if ((Test-Path -LiteralPath $requestPath) -or (Test-Path -LiteralPath $lockPath)) {
            throw 'The deadline probe left its request or exchange lock after completion.'
        }
        return [pscustomobject]@{
            error_code = $response.error_code
            reason = $response.reason
            duration_ms = $DurationMs
            request_lifetime_ms = $RequestLifetimeMs
            settlement_ms = $response.settlement_ms
            position_settled = $response.position_settled
            distance_moved = $response.distance_moved
            start_position = $response.start_position
            end_position = $response.end_position
            input_released = $response.input_released
        }
    } finally {
        if ($lockStream) { $lockStream.Dispose() }
        if (Test-Path -LiteralPath $tempPath) { Remove-Item -LiteralPath $tempPath -Force }
        $responseConfirmed = $response -and ($response.id -eq $requestId) -and ($response.input_released -eq $true)
        if ($requestPublished -and $responseConfirmed -and (Test-Path -LiteralPath $requestPath -PathType Leaf)) {
            try {
                $remaining = Get-Content -LiteralPath $requestPath -Raw -Encoding UTF8 | ConvertFrom-Json
                if ($remaining.id -eq $requestId) { Remove-Item -LiteralPath $requestPath -Force }
            } catch {}
        }
        if ($lockOwned -and ($responseConfirmed -or -not $requestPublished) -and (Test-Path -LiteralPath $lockPath -PathType Leaf)) {
            try {
                if ([IO.File]::ReadAllText($lockPath,[Text.Encoding]::ASCII) -eq $requestId) {
                    Remove-Item -LiteralPath $lockPath -Force
                }
            } catch {}
        }
        if ($cancelOwned -and $responseConfirmed -and (Test-Path -LiteralPath $cancelPath -PathType Leaf)) {
            Remove-Item -LiteralPath $cancelPath -Force
        }
    }
}

$ping = Invoke-Bridge 'ping'
Assert-True ($ping.plugin_version -eq $ExpectedPluginVersion) "Expected plugin $ExpectedPluginVersion; got $($ping.plugin_version)."
Assert-True ($ping.capabilities.mutating.player_control -eq $true) 'The running plugin does not report player control as enabled.'

$before = Invoke-Bridge 'player_state'
Assert-True ($before.dialogue.active -eq $false) 'Finish the current dialogue before running movement checks.'
Assert-True ($before.collision_support.supported -eq $true) 'The player must stand on supported ground before running movement checks.'
Assert-True ($null -ne $before.combat.enemy_hostile) 'player_state omitted the engine hostility observation for its enemy pointer.'

$collision = Invoke-Bridge 'player_collision'
$clearProbe = @($collision.obstacle_probes | Where-Object { $_.ray.ok -eq $true -and $_.ray.hit -eq $false } | Select-Object -First 1)
if ($clearProbe.Count -eq 0) { throw 'No unobstructed direction was found near the player.' }

$direction = [string]$clearProbe[0].direction
$moveDirection = switch ($direction) {
    'forward' { 'forward' }
    'backward' { 'backward' }
    'right' { 'strafe_right' }
    'left' { 'strafe_left' }
    default { throw "Unsupported collision-probe direction: $direction" }
}

$basis = if ($direction -in @('forward','backward')) {
    @($before.orientation.at)
} else {
    @($before.orientation.right)
}
$sign = if ($direction -in @('backward','left')) { -1.0 } else { 1.0 }
$invariant = [Globalization.CultureInfo]::InvariantCulture
$position = @($before.position)
$unitX = [double]::Parse([string]$basis[0], $invariant) * $sign
$unitZ = [double]::Parse([string]$basis[2], $invariant) * $sign
$startX = [double]::Parse([string]$position[0], $invariant)
$startY = [double]::Parse([string]$position[1], $invariant)
$startZ = [double]::Parse([string]$position[2], $invariant)
$targetDistance = 200.0
$target = @(
    ($startX + ($unitX * $targetDistance)),
    $startY,
    ($startZ + ($unitZ * $targetDistance))
)

$move = Invoke-Bridge 'player_move' ([ordered]@{
    direction = $moveDirection
    duration_ms = $MoveDurationMs
})
Assert-True ($move.control_ai_frames -gt 0) 'The player AI hook did not observe any movement frames.'
Assert-True ($move.distance_moved -gt 1.0) "The player did not move in a clear direction ($direction)."
Assert-True ($move.input_released -eq $true) 'player_move did not restore the previous input state.'
Assert-True ($null -ne $move.position_settled -and $null -ne $move.settlement_ms) `
    'player_move omitted post-release position settlement telemetry.'
Assert-True ($move.world_matched -eq $true) 'The active world changed during player_move.'

$walk = Invoke-Bridge 'player_walk_to' ([ordered]@{
    target = $target
    duration_ms = 5000
    tolerance = 45
    stagnation_ms = 1500
})
Assert-True ($walk.reason -eq 'target_reached' -and $walk.target_reached -eq $true) `
    "player_walk_to did not reach the target tolerance: $($walk.reason)."
Assert-True ($walk.position_settled -eq $true) 'player_walk_to reported target_reached without a settled position.'
Assert-True ($walk.movement_modifier -eq 'GAME_SLOW') 'player_walk_to did not report its slow movement modifier.'
Assert-True ($walk.settlement_ms -ge 200 -and $walk.settlement_ms -le 1200) `
    'player_walk_to returned outside its bounded position-settlement window.'
Assert-True ($walk.control_ai_frames -gt 0) 'player_walk_to did not run through player AI frames.'
Assert-True ($walk.distance_moved -gt 1.0) 'player_walk_to reported success without measurable movement.'
Assert-True ($walk.input_released -eq $true) 'player_walk_to did not restore the previous input state.'
Assert-True ($null -ne $walk.player_health_start -and $null -ne $walk.player_health_end) 'player_walk_to omitted player health observations.'
Assert-True ($walk.player_health_end -eq $walk.player_health_start) 'player_walk_to changed player health in the clear-path test.'
Assert-True ($walk.combat_interrupted -eq $false) 'player_walk_to reported a combat interruption on the clear path.'

$after = Invoke-Bridge 'player_state'
Assert-True ($after.collision_support.supported -eq $true) 'The player is not supported by the world after movement.'
$walkFollowupDelta = [Math]::Sqrt(
    [Math]::Pow(([double]$after.position[0] - [double]$walk.end_position[0]), 2) +
    [Math]::Pow(([double]$after.position[1] - [double]$walk.end_position[1]), 2) +
    [Math]::Pow(([double]$after.position[2] - [double]$walk.end_position[2]), 2))
Assert-True ($walkFollowupDelta -le 5.0) `
    "The post-settlement player_state moved $walkFollowupDelta units from the movement response endpoint."

$cancelledMove = Invoke-CancelledMovement $moveDirection 100
$postCancelPing = Invoke-Bridge 'ping'
Assert-True ($postCancelPing.ok -eq $true) 'A follow-up ping failed after movement cancellation.'
$postCancelState = Invoke-Bridge 'player_state'
Assert-True ($postCancelState.life.dead -eq $false -and $postCancelState.life.unconscious -eq $false) `
    'The player is not alive and responsive after movement cancellation.'

$deadlineProbe = $null
$postDeadlinePing = $null
if ($IncludeDeadlineProbe) {
    $deadlineCollision = Invoke-Bridge 'player_collision'
    $deadlineClearProbe = @($deadlineCollision.obstacle_probes | Where-Object {
        $_.ray.ok -eq $true -and $_.ray.hit -eq $false
    } | Select-Object -First 1)
    if ($deadlineClearProbe.Count -eq 0) { throw 'No unobstructed direction was found for the deadline probe.' }
    $deadlineDirection = switch ([string]$deadlineClearProbe[0].direction) {
        'forward' { 'forward' }
        'backward' { 'backward' }
        'right' { 'strafe_right' }
        'left' { 'strafe_left' }
        default { throw "Unsupported deadline-probe direction: $($deadlineClearProbe[0].direction)" }
    }
    $deadlineProbe = Invoke-DeadlineDuringSettlement $deadlineDirection
    $postDeadlinePing = Invoke-Bridge 'ping'
    Assert-True ($postDeadlinePing.ok -eq $true) 'A follow-up ping failed after the deadline probe.'
    $postDeadlineState = Invoke-Bridge 'player_state'
    Assert-True ($postDeadlineState.life.dead -eq $false -and $postDeadlineState.life.unconscious -eq $false) `
        'The player is not alive and responsive after the deadline probe.'
}

[pscustomobject]@{
    plugin_version = $ping.plugin_version
    direction = $direction
    move_start_position = $move.start_position
    move_end_position = $move.end_position
    move_distance = $move.distance_moved
    move_reason = $move.reason
    move_ai_frames = $move.control_ai_frames
    walk_start_position = $walk.start_position
    walk_end_position = $walk.end_position
    walk_distance = $walk.distance_moved
    walk_reason = $walk.reason
    walk_movement_modifier = $walk.movement_modifier
    walk_position_settled = $walk.position_settled
    walk_settlement_ms = $walk.settlement_ms
    walk_followup_position_delta = $walkFollowupDelta
    player_health_start = $walk.player_health_start
    player_health_end = $walk.player_health_end
    combat_interrupted = $walk.combat_interrupted
    walk_ai_frames = $walk.control_ai_frames
    target_distance = $walk.target_distance
    target_reached = $walk.target_reached
    cancellation_error = $cancelledMove.error_code
    cancellation_settlement_ms = $cancelledMove.settlement_ms
    cancellation_distance = $cancelledMove.distance_moved
    cancellation_input_released = $cancelledMove.input_released
    post_cancel_ping = $postCancelPing.ok
    deadline_probe = $deadlineProbe
    post_deadline_ping = if ($postDeadlinePing) { $postDeadlinePing.ok } else { $null }
    input_released = ($move.input_released -and $walk.input_released)
} | ConvertTo-Json -Depth 4
