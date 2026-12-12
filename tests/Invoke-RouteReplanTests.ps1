[CmdletBinding()]
param()
# Client-side re-planning of Invoke-DevBridgeRoute.ps1 against a mock client (no game needed).
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$routeScript = Join-Path $repoRoot 'client\powershell\Invoke-DevBridgeRoute.ps1'
$pwsh = (Get-Command pwsh -ErrorAction Stop).Source
$fixtureRoot = Join-Path ([IO.Path]::GetTempPath()) ("DevBridgeRouteReplan-" + [guid]::NewGuid().ToString('N'))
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
$payload = if ($PayloadJson) { $PayloadJson | ConvertFrom-Json } else { $null }
$log = $env:DEVBRIDGE_REPLAN_LOG
$mode = $env:DEVBRIDGE_REPLAN_MODE
function Step([string]$name) { @{name=$name;position=@(0,0,0)} }
$response = switch ($Command) {
    'ping' { @{ok=$true;plugin_version='1.0.0';protocol_version=1;capabilities=@{mutating=@{player_control=$true}}} }
    'game_state' { @{ok=$true;normal_control_likely_available=$true} }
    'player_state' { @{ok=$true;position=@(0,0,0);health=@{current=40};life=@{dead=$false;unconscious=$false};dialogue=@{active=$false};combat=@{enemy=$null}} }
    'menu_state' { @{ok=$true;active=$false} }
    'waypoint_inspect' { @{ok=$true;name='WP_START';position=@(0,0,0)} }
    'waynet_nearest' { @{ok=$true;name='WP_START';distance=40} }
    'waynet_route' {
        Add-Content -LiteralPath $log -Value ('ROUTE ' + $PayloadJson)
        if ($payload.avoid_edges) {
            @{ok=$true;found=$true;algorithm='Dijkstra over WayNet edges (portable planner)';cost=30;physical_walkability_verified=$false;steps=@((Step 'WP_START'),(Step 'WP_B'),(Step 'WP_TARGET'))}
        } else {
            @{ok=$true;found=$true;algorithm='Dijkstra over WayNet edges (portable planner)';cost=20;physical_walkability_verified=$false;steps=@((Step 'WP_START'),(Step 'WP_A'),(Step 'WP_TARGET'))}
        }
    }
    'player_walk_to' {
        Add-Content -LiteralPath $log -Value ('WALK ' + $payload.waypoint)
        $stall = ($payload.waypoint -eq 'WP_A') -or ($mode -eq 'exhausted' -and $payload.waypoint -eq 'WP_B')
        if ($stall) {
            @{ok=$false;error_code='movement_stalled';reason='movement_stalled';start_position=@(0,0,0);end_position=@(50,0,0);distance_moved=50;target_distance=200;target_reached=$false;input_released=$true;control_ai_frames=100;elapsed_ms=2500;player_health_start=40;player_health_end=40;combat_interrupted=$false}
        } else {
            @{ok=$true;reason='target_reached';start_position=@(0,0,0);end_position=@(10,0,0);distance_moved=10;target_distance=0;target_reached=$true;input_released=$true;control_ai_frames=5;elapsed_ms=100;player_health_start=40;player_health_end=40;combat_interrupted=$false}
        }
    }
    default { throw "Unexpected mocked command: $Command" }
}
ConvertTo-Json -InputObject $response -Compress -Depth 12
'@
[IO.File]::WriteAllText($mockClient, $mockSource, [Text.UTF8Encoding]::new($false))

function Invoke-Case([string]$Name, [string]$Mode, [int]$MaxReplans) {
    $log = Join-Path $fixtureRoot ($Name + '.log')
    $reportPath = Join-Path $fixtureRoot ($Name + '.json')
    $env:DEVBRIDGE_REPLAN_LOG = $log
    $env:DEVBRIDGE_REPLAN_MODE = $Mode
    $arguments = @('-NoProfile','-File',$routeScript,'-Start','WP_START','-Target','WP_TARGET','-GameRoot',$gameRoot,
        '-Execute','-AllowControl','-ObservationWindowMs','0','-ReportPath',$reportPath,'-ClientScript',$mockClient,
        '-MaximumReplans',[string]$MaxReplans)
    $output = & $pwsh @arguments 2>&1
    $exit = $LASTEXITCODE
    if (-not (Test-Path -LiteralPath $reportPath)) { throw "No report for case ${Name}: $output" }
    return [pscustomobject]@{
        exit = $exit
        report = (Get-Content -LiteralPath $reportPath -Raw -Encoding UTF8 | ConvertFrom-Json)
        log = @(Get-Content -LiteralPath $log -ErrorAction SilentlyContinue)
    }
}
function Assert([bool]$Condition, [string]$Message) { if (-not $Condition) { throw "FAIL: $Message" } }

try {
    $failures = 0
    # 1. Replanning recovers from a stalled segment.
    $r = Invoke-Case 'recover' 'recover' 1
    Assert ($r.exit -eq 0) "recover: exit code $($r.exit)"
    Assert ($r.report.status -eq 'COMPLETED') "recover: status $($r.report.status)"
    Assert ($r.report.replan_count -eq 1) "recover: replan_count $($r.report.replan_count)"
    Assert ($r.report.all_waypoints_reached -eq $true) 'recover: all_waypoints_reached'
    Assert (@($r.report.replans)[0].failed_segment[0] -eq 'WP_START' -and @($r.report.replans)[0].failed_segment[1] -eq 'WP_A') 'recover: failed segment recorded'
    Assert (@($r.log | Where-Object { $_ -like 'ROUTE*avoid_edges*WP_START*WP_A*' }).Count -eq 1) 'recover: second plan carries avoid_edges'
    Assert (@($r.log | Where-Object { $_ -eq 'WALK WP_B' }).Count -eq 1) 'recover: new route walked'

    # 2. Default (no replans) keeps the old behaviour.
    $r = Invoke-Case 'default' 'recover' 0
    Assert ($r.exit -eq 1 -and $r.report.status -eq 'FAILED') 'default: stalled route fails without replanning'
    Assert ($r.report.replan_count -eq 0 -and @($r.log | Where-Object { $_ -like 'ROUTE*' }).Count -eq 1) 'default: no second plan requested'

    # 3. Replan budget exhausted.
    $r = Invoke-Case 'exhausted' 'exhausted' 1
    Assert ($r.exit -eq 1 -and $r.report.status -eq 'FAILED') 'exhausted: ends FAILED'
    Assert ($r.report.replan_count -eq 1 -and $r.report.all_waypoints_reached -eq $false) 'exhausted: one replan used, route incomplete'

    [pscustomobject]@{status='PASS';cases=3} | ConvertTo-Json
} finally {
    Remove-Item Env:DEVBRIDGE_REPLAN_LOG -ErrorAction SilentlyContinue
    Remove-Item Env:DEVBRIDGE_REPLAN_MODE -ErrorAction SilentlyContinue
    if (Test-Path -LiteralPath $fixtureRoot) { Remove-Item -LiteralPath $fixtureRoot -Recurse -Force }
}
