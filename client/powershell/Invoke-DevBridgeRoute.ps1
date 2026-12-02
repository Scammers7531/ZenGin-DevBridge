[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateNotNullOrEmpty()][string]$Start,
    [Parameter(Mandatory=$true)][ValidateNotNullOrEmpty()][string]$Target,
    [Parameter(Mandatory=$true)][string]$GameRoot,
    [switch]$PlanOnly,
    [switch]$Execute,
    [switch]$AllowControl,
    [ValidateRange(1,32)][int]$MaximumWaypoints=12,
    [ValidateRange(100,30000)][int]$DurationMs=8000,
    [ValidateRange(20,1000)][int]$Tolerance=100,
    [ValidateRange(500,10000)][int]$StagnationMs=2500,
    [ValidateRange(1,900)][int]$MaximumDurationSeconds=180,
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
    $gameState.normal_control_likely_available -ne $true -or $menu.active)) {
    throw 'The player is in a dialog, menu, incapacitated, or otherwise not reported as controllable; route was not executed.'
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
$started=[DateTime]::UtcNow
if ($Execute) {
    $executionTargets=[Collections.Generic.List[object]]::new()
    if ($startDistance -gt $Tolerance) { $executionTargets.Add([pscustomobject]@{name=$Start;kind='approach_start'}) }
    for ($index=1; $index -lt $steps.Count; $index++) { $executionTargets.Add([pscustomobject]@{name=[string]$steps[$index].name;kind='route_waypoint'}) }
    for ($index=0; $index -lt $executionTargets.Count; $index++) {
        if (([DateTime]::UtcNow-$started).TotalSeconds -ge $MaximumDurationSeconds) { $status='TIMEOUT'; break }
        $waypoint=[string]$executionTargets[$index].name
        $response=Invoke-DevBridgeClient 'player_walk_to' ([ordered]@{
            waypoint=$waypoint;duration_ms=$DurationMs;tolerance=$Tolerance;stagnation_ms=$StagnationMs
        }) ([Math]::Min(40,[Math]::Ceiling($DurationMs/1000)+8))
        $segmentStatus=if($response.ok -and $response.target_reached){'REACHED'}
            elseif($response.error_code -in @('movement_stalled','movement_timeout','target_not_reached')){'FAILED'}
            elseif($response.ok){'FAILED'}else{'ERROR'}
        $segments.Add([pscustomobject]@{
            index=$index;kind=$executionTargets[$index].kind;waypoint=$waypoint;status=$segmentStatus;reason=$response.reason
            start_position=$response.start_position;end_position=$response.end_position
            distance_moved=$response.distance_moved;target_distance=$response.target_distance
            target_reached=$response.target_reached;input_released=$response.input_released
            control_ai_frames=$response.control_ai_frames;elapsed_ms=$response.elapsed_ms
            error_code=$response.error_code;error=$response.error
        })
        if ($segmentStatus -ne 'REACHED' -or $response.input_released -ne $true) { $status='FAILED'; break }
    }
}
$result=[pscustomobject]@{
    status=$status;plugin_version=$ping.plugin_version;protocol_version=$ping.protocol_version
    start=$Start;target=$Target;algorithm=$route.algorithm;graph_cost=$route.cost
    graph_walkability_verified=$route.physical_walkability_verified
    player_start_position=$playerPosition;start_waypoint_position=$startPosition;player_distance_to_start=$startDistance
    control_state_verified=($gameState.normal_control_likely_available -eq $true -and -not $player.dialogue.active -and -not $menu.active)
    planned_waypoints=@($steps | ForEach-Object { $_.name })
    executed_segments=$segments.ToArray();segments_reached=@($segments | Where-Object status -eq 'REACHED').Count
    all_waypoints_reached=($status -eq 'COMPLETED' -and ($segments.Count -eq ([Math]::Max(0,$steps.Count-1)+[int]($startDistance -gt $Tolerance))))
    elapsed_ms=[int]([DateTime]::UtcNow-$started).TotalMilliseconds
    control_enabled=[bool]$Execute;maximum_waypoints=$MaximumWaypoints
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
