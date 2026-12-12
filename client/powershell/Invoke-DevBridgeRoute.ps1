[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateNotNullOrEmpty()][string]$Start,
    [Parameter(Mandatory=$true)][ValidateNotNullOrEmpty()][string]$Target,
    [Parameter(Mandatory=$true)][string]$GameRoot,
    [switch]$PlanOnly,
    [switch]$Execute,
    [switch]$AllowControl,
    [ValidateRange(1,32)][int]$MaximumWaypoints=12,
    [ValidateRange(100,30000)][int]$DurationMs=15000,
    [ValidateRange(20,1000)][int]$Tolerance=100,
    [ValidateRange(500,10000)][int]$StagnationMs=2500,
    [ValidateRange(0,30000)][int]$ObservationWindowMs=5000,
    [ValidateRange(100,2000)][int]$ObservationPollMs=500,
    [ValidateRange(1,900)][int]$MaximumDurationSeconds=180,
    [ValidateRange(0,5)][int]$MaximumReplans=0,
    [string]$ReportPath,
    [string]$ClientScript=(Join-Path $PSScriptRoot 'Query-DevBridge.ps1')
)

$ErrorActionPreference='Stop'
if ($PlanOnly -eq $Execute) { throw 'Specify exactly one of -PlanOnly or -Execute.' }
if ($Execute -and -not $AllowControl) { throw '-Execute requires the explicit -AllowControl switch.' }
$resolvedRoot=[IO.Path]::GetFullPath($GameRoot)
if (-not (Test-Path -LiteralPath (Join-Path $resolvedRoot 'System\Gothic2.exe') -PathType Leaf)) {
    throw "GameRoot does not contain System\Gothic2.exe: $resolvedRoot"
}
$ClientScript=[IO.Path]::GetFullPath($ClientScript)
if (-not (Test-Path -LiteralPath $ClientScript -PathType Leaf)) { throw "Client script not found: $ClientScript" }

$configPath=Join-Path $resolvedRoot 'ZenGinDevBridge.config.json'
$config=[ordered]@{exchange_directory='ZenGinDevBridge';allow_player_control=$false}
if (Test-Path -LiteralPath $configPath -PathType Leaf) {
    $loaded=Get-Content -LiteralPath $configPath -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($loaded.exchange_directory) { $config.exchange_directory=[string]$loaded.exchange_directory }
    if ($null -ne $loaded.allow_player_control) { $config.allow_player_control=[bool]$loaded.allow_player_control }
}
if ([string]::IsNullOrWhiteSpace($config.exchange_directory) -or $config.exchange_directory -in @('.','..') -or $config.exchange_directory -match '[/\\:]') {
    throw 'exchange_directory must be a single directory name.'
}
if ($Execute -and -not $config.allow_player_control) {
    throw 'The local configuration must set allow_player_control=true before route execution.'
}

function Invoke-DevBridgeClient([string]$Command,[System.Collections.IDictionary]$Payload,[int]$TimeoutSeconds) {
    $pwsh=Join-Path $PSHOME 'pwsh.exe'
    if (-not (Test-Path -LiteralPath $pwsh -PathType Leaf)) { throw "PowerShell 7 executable not found: $pwsh" }
    $startInfo=[Diagnostics.ProcessStartInfo]::new($pwsh)
    $startInfo.UseShellExecute=$false
    $startInfo.RedirectStandardOutput=$true
    $startInfo.RedirectStandardError=$true
    foreach($argument in @('-NoProfile','-File',$ClientScript,'-Command',$Command,'-TimeoutSeconds',[string]$TimeoutSeconds,'-GameRoot',$resolvedRoot)) {
        [void]$startInfo.ArgumentList.Add($argument)
    }
    if ($Payload.Count -gt 0) {
        [void]$startInfo.ArgumentList.Add('-PayloadJson')
        [void]$startInfo.ArgumentList.Add((ConvertTo-Json -InputObject $Payload -Compress -Depth 16))
    }
    $process=[Diagnostics.Process]::new(); $process.StartInfo=$startInfo
    try {
        [void]$process.Start()
        $stdout=$process.StandardOutput.ReadToEndAsync(); $stderr=$process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(($TimeoutSeconds+8)*1000)) {
            try { $process.Kill($true) } catch {}
            throw "Client process timed out while running '$Command'."
        }
        $outText=$stdout.GetAwaiter().GetResult(); $errText=$stderr.GetAwaiter().GetResult()
        try { $response=$outText | ConvertFrom-Json -ErrorAction Stop }
        catch { throw "Client '$Command' returned invalid JSON. $($errText.Trim()) $($outText.Trim())" }
        return $response
    } finally { $process.Dispose() }
}

function Test-HostilePlayerEnemy($PlayerState) {
    $enemy=$PlayerState.combat.enemy
    if (-not $enemy) { return $false }
    $hostilityProperty=$PlayerState.combat.PSObject.Properties['enemy_hostile']
    if ($null -eq $hostilityProperty) { return $true }
    return [bool]$hostilityProperty.Value
}

$ping=Invoke-DevBridgeClient 'ping' ([ordered]@{}) 10
if (-not $ping.ok) { throw 'DevBridge ping failed; route was not planned or executed.' }
if ($Execute -and $ping.capabilities.mutating.player_control -ne $true) {
    throw 'The running plugin does not report player_control enabled; route was not executed.'
}
$gameState=Invoke-DevBridgeClient 'game_state' ([ordered]@{}) 10
$player=Invoke-DevBridgeClient 'player_state' ([ordered]@{}) 10
$menu=Invoke-DevBridgeClient 'menu_state' ([ordered]@{}) 10
if (-not $gameState.ok -or -not $player.ok -or -not $menu.ok) { throw 'Could not verify the current game-control state.' }
if ($Execute -and ($player.dialogue.active -or $player.life.dead -or $player.life.unconscious -or
    $gameState.normal_control_likely_available -ne $true -or $menu.active -or (Test-HostilePlayerEnemy $player))) {
    throw 'The player is in a dialog, menu, combat, incapacitated, or otherwise not reported as controllable; route was not executed.'
}
$startState=Invoke-DevBridgeClient 'waypoint_inspect' ([ordered]@{name=$Start}) 10
if (-not $startState.ok) { throw "Start waypoint could not be inspected: $($startState.error_code) $($startState.error)" }
$playerPosition=@($player.position | ForEach-Object { [double]$_ })
$startPosition=@($startState.position | ForEach-Object { [double]$_ })
$startDistance=[Math]::Sqrt([Math]::Pow($playerPosition[0]-$startPosition[0],2)+[Math]::Pow($playerPosition[1]-$startPosition[1],2)+[Math]::Pow($playerPosition[2]-$startPosition[2],2))
$route=Invoke-DevBridgeClient 'waynet_route' ([ordered]@{start=$Start;target=$Target;max_nodes=20000}) 20
if (-not $route.ok) { throw "waynet_route failed: $($route.error_code) $($route.error)" }
if (-not $route.found) { throw 'No graph route was found; no movement was requested.' }
$steps=@($route.steps)
if ($steps.Count -lt 1) { throw 'The route response contains no waypoints.' }
if ($steps.Count -gt $MaximumWaypoints) { throw "The route contains $($steps.Count) waypoints; limit is $MaximumWaypoints. No movement was requested." }

$segments=[Collections.Generic.List[object]]::new()
$status=if($PlanOnly){'PLANNED'}else{'COMPLETED'}
$replanCount=0
$replans=[Collections.Generic.List[object]]::new()
$started=[DateTime]::UtcNow
if ($Execute) {
    $executionTargets=[Collections.Generic.List[object]]::new()
    if ($startDistance -gt $Tolerance) { $executionTargets.Add([pscustomobject]@{name=$Start;kind='approach_start'}) }
    for ($index=1; $index -lt $steps.Count; $index++) { $executionTargets.Add([pscustomobject]@{name=[string]$steps[$index].name;kind='route_waypoint'}) }
    $replanCount=0
    $avoidEdges=[Collections.Generic.List[object]]::new()
    $replans=[Collections.Generic.List[object]]::new()
    $previousName=$Start
    for ($index=0; $index -lt $executionTargets.Count; $index++) {
        if (([DateTime]::UtcNow-$started).TotalSeconds -ge $MaximumDurationSeconds) { $status='TIMEOUT'; break }
        $waypoint=[string]$executionTargets[$index].name
        $response=Invoke-DevBridgeClient 'player_walk_to' ([ordered]@{
            waypoint=$waypoint;duration_ms=$DurationMs;tolerance=$Tolerance;stagnation_ms=$StagnationMs
        }) ([Math]::Min(40,[Math]::Ceiling($DurationMs/1000)+8))
        $segmentStatus=if($response.ok -and $response.target_reached){'REACHED'}
            elseif($response.error_code -in @('movement_stalled','movement_timeout','target_not_reached','combat_started','player_damaged','player_unavailable','player_dead')){'FAILED'}
            elseif($response.ok){'FAILED'}else{'ERROR'}
        $postObservation=$null
        $observationReason=$null
        if ($segmentStatus -eq 'REACHED') {
            $expectedHealth=$response.player_health_end
            if ($null -eq $expectedHealth) {
                $observationReason='health_observation_unavailable'
            } else {
                $observationStarted=[DateTime]::UtcNow
                do {
                    if (([DateTime]::UtcNow-$started).TotalSeconds -ge $MaximumDurationSeconds) {
                        $observationReason='route_timeout'
                        $status='TIMEOUT'
                        break
                    }
                    $observed=Invoke-DevBridgeClient 'player_state' ([ordered]@{}) 10
                    if (-not $observed.ok) {
                        $observationReason='observer_unavailable'
                        break
                    }
                    $observedHealth=[int]$observed.health.current
                    $enemy=$observed.combat.enemy
                    $enemyHostile=Test-HostilePlayerEnemy $observed
                    $elapsedObservation=[int]([DateTime]::UtcNow-$observationStarted).TotalMilliseconds
                    $postObservation=[pscustomobject]@{
                        elapsed_ms=$elapsedObservation;player_health=$observedHealth
                        player_dead=[bool]$observed.life.dead
                        player_unconscious=[bool]$observed.life.unconscious
                        combat_enemy=if($enemy){$enemy.name}else{$null}
                        combat_enemy_vob_id=if($enemy){$enemy.vob_id}else{$null}
                        combat_enemy_hostile=$enemyHostile
                    }
                    if ($observed.life.dead) {
                        $observationReason='player_dead'
                        break
                    }
                    if ($observed.life.unconscious) {
                        $observationReason='player_unconscious'
                        break
                    }
                    if ($observedHealth -lt [int]$expectedHealth) {
                        $observationReason='player_damaged'
                        break
                    }
                    if ($enemyHostile) {
                        $observationReason='combat_started'
                        break
                    }
                    $remaining=$ObservationWindowMs-$elapsedObservation
                    if ($remaining -le 0) { break }
                    Start-Sleep -Milliseconds ([Math]::Min($ObservationPollMs,$remaining))
                } while ($true)
            }
            if ($observationReason) {
                $segmentStatus='FAILED'
                if ($status -ne 'TIMEOUT') { $status='FAILED' }
            }
        }
        $reportedDeadAfterTarget = $response.error_code -eq 'player_dead' -or
            ($null -ne $response.player_health_end -and [int]$response.player_health_end -le 0)
        if (-not $observationReason -and $response.ok -eq $true -and $response.target_reached -eq $true -and $reportedDeadAfterTarget) {
            $observationReason='player_dead'
            $segmentStatus='FAILED'
            if ($status -ne 'TIMEOUT') { $status='FAILED' }
        }
        $segmentReason=if($observationReason){$observationReason}else{$response.reason}
        $segmentPlayerDied = $observationReason -eq 'player_dead' -or $response.error_code -eq 'player_dead'
        if ($null -ne $response.player_health_end -and [int]$response.player_health_end -le 0) { $segmentPlayerDied = $true }
        $segmentPlayerUnconscious = $observationReason -eq 'player_unconscious'
        $segments.Add([pscustomobject]@{
            index=$index;kind=$executionTargets[$index].kind;waypoint=$waypoint;status=$segmentStatus;reason=$segmentReason
            start_position=$response.start_position;end_position=$response.end_position
            distance_moved=$response.distance_moved;target_distance=$response.target_distance
            target_reached=$response.target_reached;input_released=$response.input_released
            control_ai_frames=$response.control_ai_frames;elapsed_ms=$response.elapsed_ms
            player_health_start=$response.player_health_start;player_health_end=$response.player_health_end
            player_died=$segmentPlayerDied;player_unconscious=$segmentPlayerUnconscious
            player_health_observed_end=if($postObservation){$postObservation.player_health}else{$response.player_health_end}
            combat_interrupted=($response.combat_interrupted -eq $true -or $observationReason -in @('combat_started','player_damaged','player_dead'))
            post_observation=$postObservation
            error_code=$response.error_code;error=$response.error
        })
        if ($segmentStatus -eq 'REACHED' -and $executionTargets[$index].kind -eq 'route_waypoint') { $previousName=$waypoint }
        # Client-side re-planning: a stalled or timed-out route segment blocks that edge and a new route is
        # planned from the nearest waypoint. Never for combat, damage, death or observation failures.
        if ($segmentStatus -eq 'FAILED' -and -not $observationReason -and $executionTargets[$index].kind -eq 'route_waypoint' -and
            $replanCount -lt $MaximumReplans -and $response.error_code -in @('movement_stalled','movement_timeout') -and
            $response.input_released -eq $true -and $response.end_position) {
            $avoidEdges.Add([string[]]@($previousName,$waypoint))
            $nearest=Invoke-DevBridgeClient 'waynet_nearest' ([ordered]@{position=@($response.end_position | ForEach-Object { [double]$_ })}) 10
            $newRoute=$null
            if ($nearest.ok -and $nearest.name) {
                $newRoute=Invoke-DevBridgeClient 'waynet_route' ([ordered]@{start=[string]$nearest.name;target=$Target;max_nodes=20000;avoid_edges=$avoidEdges.ToArray()}) 20
            }
            $newSteps=if($newRoute -and $newRoute.ok -and $newRoute.found){@($newRoute.steps)}else{@()}
            $accepted=($newSteps.Count -ge 1 -and $newSteps.Count -le $MaximumWaypoints)
            $replans.Add([pscustomobject]@{
                attempt=$replanCount+1;failed_segment=@($previousName,$waypoint);restart_waypoint=$(if($nearest.ok){[string]$nearest.name}else{$null})
                found=($newSteps.Count -gt 0);accepted=$accepted;planned_waypoints=@($newSteps | ForEach-Object { $_.name })
            })
            if ($accepted) {
                $replanCount++
                $steps=$newSteps
                $executionTargets.Clear()
                $executionTargets.Add([pscustomobject]@{name=[string]$steps[0].name;kind='approach_start'})
                for ($k=1; $k -lt $steps.Count; $k++) { $executionTargets.Add([pscustomobject]@{name=[string]$steps[$k].name;kind='route_waypoint'}) }
                $previousName=[string]$steps[0].name
                $index=-1
                continue
            }
        }
        if ($segmentStatus -ne 'REACHED' -or $response.input_released -ne $true) {
            if ($status -ne 'TIMEOUT') { $status='FAILED' }
            break
        }
    }
}
$healthStart=if($segments.Count -gt 0){$segments[0].player_health_start}else{$null}
$healthEnd=if($segments.Count -gt 0){$segments[$segments.Count-1].player_health_observed_end}else{$null}
$combatInterrupted=@($segments | Where-Object { $_.combat_interrupted -eq $true }).Count -gt 0
$playerDied=@($segments | Where-Object { $_.player_died -eq $true }).Count -gt 0
$playerUnconscious=@($segments | Where-Object { $_.player_unconscious -eq $true }).Count -gt 0
$result=[pscustomobject]@{
    status=$status;plugin_version=$ping.plugin_version;protocol_version=$ping.protocol_version
    start=$Start;target=$Target;algorithm=$route.algorithm;graph_cost=$route.cost
    graph_walkability_verified=$route.physical_walkability_verified
    player_start_position=$playerPosition;start_waypoint_position=$startPosition;player_distance_to_start=$startDistance
    control_state_verified=($gameState.normal_control_likely_available -eq $true -and -not $player.dialogue.active -and -not $menu.active)
    player_health_start=$healthStart;player_health_end=$healthEnd;combat_interrupted=$combatInterrupted;player_died=$playerDied;player_unconscious=$playerUnconscious
    planned_waypoints=@($steps | ForEach-Object { $_.name })
    executed_segments=$segments.ToArray();segments_reached=@($segments | Where-Object status -eq 'REACHED').Count
    all_waypoints_reached=$(if($replanCount -gt 0){($status -eq 'COMPLETED' -and $segments.Count -gt 0 -and $segments[$segments.Count-1].status -eq 'REACHED' -and $segments[$segments.Count-1].waypoint -eq $Target)}else{($status -eq 'COMPLETED' -and ($segments.Count -eq ([Math]::Max(0,$steps.Count-1)+[int]($startDistance -gt $Tolerance))))})
    replan_count=$replanCount;maximum_replans=$MaximumReplans;replans=$replans.ToArray()
    elapsed_ms=[int]([DateTime]::UtcNow-$started).TotalMilliseconds
    control_enabled=[bool]$Execute;maximum_waypoints=$MaximumWaypoints
    observation_window_ms=$ObservationWindowMs;observation_poll_ms=$ObservationPollMs
}
$json=ConvertTo-Json -InputObject $result -Depth 20
if ($ReportPath) {
    $fullReport=[IO.Path]::GetFullPath($ReportPath)
    $reportDirectory=Split-Path -Parent $fullReport
    if ($reportDirectory -and -not(Test-Path -LiteralPath $reportDirectory -PathType Container)) { [void][IO.Directory]::CreateDirectory($reportDirectory) }
    [IO.File]::WriteAllText($fullReport,$json,[Text.UTF8Encoding]::new($false))
}
Write-Output $json
if ($status -in @('FAILED','TIMEOUT')) { exit 1 }
