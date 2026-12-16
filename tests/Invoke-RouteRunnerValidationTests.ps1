[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
& (Join-Path $repoRoot 'scripts\Assert-DevBridgeDiskSpace.ps1') `
    -Path @($repoRoot, [IO.Path]::GetTempPath()) -Operation 'test'
$routeScript = Join-Path $repoRoot 'client\powershell\Invoke-DevBridgeRoute.ps1'
$pwsh = (Get-Command pwsh -ErrorAction Stop).Source
$fixtureRoot = Join-Path ([IO.Path]::GetTempPath()) ("DevBridgeRouteValidation-" + [guid]::NewGuid().ToString('N'))
$gameRoot = Join-Path $fixtureRoot 'Game'
$systemRoot = Join-Path $gameRoot 'System'
[void][IO.Directory]::CreateDirectory($systemRoot)
[IO.File]::WriteAllBytes((Join-Path $systemRoot 'Gothic2.exe'), [byte[]]@())
[IO.File]::WriteAllText((Join-Path $gameRoot 'ZenGinDevBridge.config.json'), '{"exchange_directory":"ZenGinDevBridge","allow_player_control":true}')

$mockClient = Join-Path $fixtureRoot 'Mock-DevBridgeClient.ps1'
$mockSource = @'
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Command,
    [int]$TimeoutSeconds = 10,
    [string]$GameRoot,
    [string]$PayloadJson
)
$ErrorActionPreference = 'Stop'
$response = switch ($Command) {
    'ping' {
        @{ok=$true;plugin_version='0.4.0';protocol_version=1;capabilities=@{mutating=@{player_control=$true}}}
    }
    'game_state' { @{ok=$true;normal_control_likely_available=$true} }
    'player_state' {
        $count = 0
        if (Test-Path -LiteralPath $env:DEVBRIDGE_ROUTE_VALIDATION_STATE) {
            $count = [int](Get-Content -LiteralPath $env:DEVBRIDGE_ROUTE_VALIDATION_STATE -Raw)
        }
        [IO.File]::WriteAllText($env:DEVBRIDGE_ROUTE_VALIDATION_STATE, [string]($count + 1))
        $dead = $env:DEVBRIDGE_ROUTE_VALIDATION_MODE -eq 'dead' -and $count -ge 1
        $unconscious = $env:DEVBRIDGE_ROUTE_VALIDATION_MODE -eq 'unconscious' -and $count -ge 1
        @{ok=$true;position=@(0,0,0);health=@{current=$(if($dead){0}else{40})};life=@{dead=$dead;unconscious=$unconscious};dialogue=@{active=$false};combat=@{enemy=$null}}
    }
    'menu_state' { @{ok=$true;active=$false} }
    'waypoint_inspect' { @{ok=$true;name='WP_START';position=@(0,0,0)} }
    'waynet_route' {
        $steps=if($env:DEVBRIDGE_ROUTE_VALIDATION_MODE -eq 'remaining-budget') {@(@{name='WP_START'},@{name='WP_MID'},@{name='WP_TARGET'})} else {@(@{name='WP_START'},@{name='WP_TARGET'})}
        @{ok=$true;found=$true;algorithm='Dijkstra over WayNet edges';cost=10;physical_walkability_verified=$false;steps=$steps}
    }
    'player_walk_to' {
        $movePayload = $PayloadJson | ConvertFrom-Json
        [IO.File]::AppendAllText($env:DEVBRIDGE_ROUTE_VALIDATION_DURATION, ([string][int]$movePayload.duration_ms + [Environment]::NewLine))
        if ($env:DEVBRIDGE_ROUTE_VALIDATION_MODE -eq 'remaining-budget' -and (Get-Content -LiteralPath $env:DEVBRIDGE_ROUTE_VALIDATION_DURATION).Count -eq 1) {
            Start-Sleep -Milliseconds 1200
        }
        if ($env:DEVBRIDGE_ROUTE_VALIDATION_MODE -in @('death-during-segment','explicit-player-dead')) {
            $deathCode=if($env:DEVBRIDGE_ROUTE_VALIDATION_MODE -eq 'explicit-player-dead'){'player_dead'}else{'player_unavailable'}
            @{ok=$false;error_code=$deathCode;reason=$deathCode;start_position=@(0,0,0);end_position=@(10,0,0);distance_moved=10;target_distance=0;target_reached=$false;input_released=$true;control_ai_frames=5;elapsed_ms=100;player_health_start=40;player_health_end=0;combat_interrupted=$false}
        } elseif ($env:DEVBRIDGE_ROUTE_VALIDATION_MODE -eq 'stalled') {
            @{ok=$false;error_code='movement_stalled';reason='movement_stalled';start_position=@(0,0,0);end_position=@(52.214,0,0);distance_moved=52.214;target_distance=203.0;target_reached=$false;input_released=$true;control_ai_frames=115;elapsed_ms=2500;player_health_start=40;player_health_end=40;combat_interrupted=$false}
        } elseif ($env:DEVBRIDGE_ROUTE_VALIDATION_MODE -eq 'response-zero-health') {
            @{ok=$true;reason='target_reached';start_position=@(0,0,0);end_position=@(10,0,0);distance_moved=10;target_distance=0;target_reached=$true;input_released=$true;control_ai_frames=5;elapsed_ms=100;player_health_start=40;player_health_end=0;combat_interrupted=$false}
        } elseif ($env:DEVBRIDGE_ROUTE_VALIDATION_MODE -eq 'response-player-dead-code') {
            @{ok=$true;error_code='player_dead';reason='target_reached';start_position=@(0,0,0);end_position=@(10,0,0);distance_moved=10;target_distance=0;target_reached=$true;input_released=$true;control_ai_frames=5;elapsed_ms=100;player_health_start=40;player_health_end=40;combat_interrupted=$false}
        } else {
            @{ok=$true;reason='target_reached';start_position=@(0,0,0);end_position=@(10,0,0);distance_moved=10;target_distance=0;target_reached=$true;input_released=$true;control_ai_frames=5;elapsed_ms=100;player_health_start=40;player_health_end=40;combat_interrupted=$false}
        }
    }
    default { throw "Unexpected mocked command: $Command" }
}
ConvertTo-Json -InputObject $response -Compress -Depth 12
'@
[IO.File]::WriteAllText($mockClient, $mockSource, [Text.UTF8Encoding]::new($false))

$oldStatePath = $env:DEVBRIDGE_ROUTE_VALIDATION_STATE
$oldMode = $env:DEVBRIDGE_ROUTE_VALIDATION_MODE
$oldDurationPath = $env:DEVBRIDGE_ROUTE_VALIDATION_DURATION
try {
    $results = [Collections.Generic.List[object]]::new()
    foreach ($case in @(
        @{name='subsequent segment is capped by remaining route budget';mode='remaining-budget';expectedExit=0;expectedStatus='COMPLETED';expectedDead=$false;expectedComplete=$true;expectedReason=$null;expectedDuration=10000;maxDuration=8;segmentCount=2},
        @{name='death detected with zero observation window';mode='dead';expectedExit=1;expectedStatus='FAILED';expectedDead=$true;expectedComplete=$false;expectedReason='player_dead'},
        @{name='unconscious state after apparent target arrival fails route';mode='unconscious';expectedExit=1;expectedStatus='FAILED';expectedDead=$false;expectedUnconscious=$true;expectedComplete=$false;expectedReason='player_unconscious'},
        @{name='zero health in target-reached response overrides stale alive sample';mode='response-zero-health';expectedExit=1;expectedStatus='FAILED';expectedDead=$true;expectedComplete=$false;expectedReason='player_dead'},
        @{name='player_dead error in target-reached response overrides stale alive sample';mode='response-player-dead-code';expectedExit=1;expectedStatus='FAILED';expectedDead=$true;expectedComplete=$false;expectedReason='player_dead'},
        @{name='death reported by failed movement response';mode='death-during-segment';expectedExit=1;expectedStatus='FAILED';expectedDead=$true;expectedComplete=$false;expectedReason='player_unavailable'},
        @{name='explicit player_dead response is a failed terminal segment';mode='explicit-player-dead';expectedExit=1;expectedStatus='FAILED';expectedDead=$true;expectedComplete=$false;expectedReason='player_dead'},
        @{name='stalled movement fails safely and retains segment evidence';mode='stalled';expectedExit=1;expectedStatus='FAILED';expectedDead=$false;expectedComplete=$false;expectedReason='movement_stalled';expectedMoved=52.214},
        @{name='healthy route remains complete with zero observation window';mode='alive';expectedExit=0;expectedStatus='COMPLETED';expectedDead=$false;expectedComplete=$true;expectedReason=$null}
    )) {
        $statePath = Join-Path $fixtureRoot ($case.mode + '-player-state-count.txt')
        $durationPath = Join-Path $fixtureRoot ($case.mode + '-move-duration.txt')
        Remove-Item -LiteralPath $statePath -Force -ErrorAction SilentlyContinue
        Remove-Item -LiteralPath $durationPath -Force -ErrorAction SilentlyContinue
        $env:DEVBRIDGE_ROUTE_VALIDATION_STATE = $statePath
        $env:DEVBRIDGE_ROUTE_VALIDATION_MODE = $case.mode
        $env:DEVBRIDGE_ROUTE_VALIDATION_DURATION = $durationPath
        $reportPath = Join-Path $fixtureRoot ($case.mode + '-route-report.json')
        $startInfo = [Diagnostics.ProcessStartInfo]::new($pwsh)
        $startInfo.UseShellExecute = $false
        $startInfo.RedirectStandardOutput = $true
        $startInfo.RedirectStandardError = $true
        $routeArguments=@('-NoProfile','-File',$routeScript,'-Start','WP_START','-Target','WP_TARGET',
            '-GameRoot',$gameRoot,'-Execute','-AllowControl','-ObservationWindowMs','0','-ReportPath',$reportPath,
            '-ClientScript',$mockClient)
        if ($case.ContainsKey('maxDuration')) { $routeArguments += @('-MaximumDurationSeconds',[string]$case.maxDuration,'-DurationMs','10000') }
        foreach ($argument in $routeArguments) { [void]$startInfo.ArgumentList.Add($argument) }
        $process = [Diagnostics.Process]::new()
        $process.StartInfo = $startInfo
        [void]$process.Start()
        $stdoutTask = $process.StandardOutput.ReadToEndAsync()
        $stderrTask = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(30000)) {
            try { $process.Kill($true) } catch {}
            throw "Route validation case timed out: $($case.name)"
        }
        $stdout = $stdoutTask.GetAwaiter().GetResult()
        $stderr = $stderrTask.GetAwaiter().GetResult()
        $exitCode = $process.ExitCode
        $process.Dispose()
        if (-not (Test-Path -LiteralPath $reportPath -PathType Leaf)) {
            throw "Route validation case did not write a report: $($case.name). $stderr $stdout"
        }
        $report = Get-Content -LiteralPath $reportPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($exitCode -ne $case.expectedExit) { throw "Unexpected exit code for '$($case.name)': $exitCode. $stderr" }
        if ($report.status -ne $case.expectedStatus) { throw "Unexpected route status for '$($case.name)': $($report.status)" }
        if ([bool]$report.player_died -ne $case.expectedDead) { throw "Unexpected player_died value for '$($case.name)'" }
        $expectedUnconscious = if ($case.ContainsKey('expectedUnconscious')) { [bool]$case.expectedUnconscious } else { $false }
        if ([bool]$report.player_unconscious -ne $expectedUnconscious) { throw "Unexpected player_unconscious value for '$($case.name)'" }
        if ($report.all_waypoints_reached -ne $case.expectedComplete) { throw "Unexpected all_waypoints_reached value for '$($case.name)'" }
        if ($case.expectedReason -and $report.executed_segments[0].reason -ne $case.expectedReason) {
            throw "Expected segment reason '$($case.expectedReason)' for '$($case.name)', got '$($report.executed_segments[0].reason)'"
        }
        if ($case.ContainsKey('expectedMoved') -and [Math]::Abs([double]$report.executed_segments[0].distance_moved - [double]$case.expectedMoved) -gt 0.001) {
            throw "Unexpected segment distance for '$($case.name)': $($report.executed_segments[0].distance_moved)"
        }
        if ($case.mode -in @('stalled','death-during-segment','explicit-player-dead','unconscious') -and $report.executed_segments[0].input_released -ne $true) {
            throw "Failed movement did not report released input for '$($case.name)'"
        }
        $expectedStateReads = if ($case.mode -in @('death-during-segment','explicit-player-dead','stalled')) { 1 } elseif ($case.ContainsKey('segmentCount')) { 1 + [int]$case.segmentCount } else { 2 }
        if ([int](Get-Content -LiteralPath $statePath -Raw) -ne $expectedStateReads) { throw "Unexpected player_state read count for '$($case.name)'" }
        $requestedDurations=@(Get-Content -LiteralPath $durationPath | ForEach-Object {[int]$_})
        if ($case.ContainsKey('segmentCount') -and $requestedDurations.Count -ne $case.segmentCount) { throw "Expected $($case.segmentCount) requested segments for '$($case.name)', got $($requestedDurations.Count)" }
        $expectedDuration=if($case.ContainsKey('expectedDuration')) {[int]$case.expectedDuration} else {15000}
        if ($case.mode -eq 'remaining-budget') {
            if ($requestedDurations[0] -gt $expectedDuration -or $requestedDurations[0] -lt 100) {
                throw "Unexpected first segment duration for '$($case.name)': $($requestedDurations[0])"
            }
        } elseif ($requestedDurations[0] -ne $expectedDuration) {
            throw "Unexpected first segment duration for '$($case.name)': $($requestedDurations[0])"
        }
        if ($case.mode -eq 'remaining-budget' -and ($requestedDurations[1] -ge $requestedDurations[0] -or $requestedDurations[1] -lt 100)) {
            throw "Second segment was not bounded by the remaining route budget: $($requestedDurations[1]) ms"
        }
        $results.Add([pscustomobject]@{test=$case.name;status='PASS';route_status=$report.status;player_died=$report.player_died;player_unconscious=$report.player_unconscious;all_waypoints_reached=$report.all_waypoints_reached;segment_reason=$report.executed_segments[0].reason;input_released=$report.executed_segments[0].input_released;duration_ms=$requestedDurations})
    }
    [pscustomobject]@{status='PASS';tests=$results.ToArray();passed=$results.Count;failed=0} | ConvertTo-Json -Depth 6
} finally {
    $env:DEVBRIDGE_ROUTE_VALIDATION_STATE = $oldStatePath
    $env:DEVBRIDGE_ROUTE_VALIDATION_MODE = $oldMode
    $env:DEVBRIDGE_ROUTE_VALIDATION_DURATION = $oldDurationPath
    if (Test-Path -LiteralPath $fixtureRoot) { Remove-Item -LiteralPath $fixtureRoot -Recurse -Force }
}
