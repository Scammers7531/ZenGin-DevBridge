[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$GameRoot)

$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($GameRoot)
& (Join-Path $PSScriptRoot '../scripts/Assert-DevBridgeDiskSpace.ps1') -Path @($root, [IO.Path]::GetTempPath()) -Operation 'runtime test'
$config = Get-Content -LiteralPath (Join-Path $root 'ZenGinDevBridge.config.json') -Raw | ConvertFrom-Json
if ($config.allow_player_control -ne $true -or $config.allow_world_interactions -ne $true) {
    throw 'This test requires player control and world interactions in an isolated testbed.'
}
$client = Join-Path $PSScriptRoot '../client/powershell/Query-DevBridge.ps1'
$cases = @(
    @{ name='stale handle'; keys=@('GAME_ACTION','GAME_UP'); duration=1000; expected='stale_vob' },
    @{ name='invalid keys'; keys=@('GAME_ACTION','GAME_SMOVE'); duration=1000; expected='invalid_request' },
    @{ name='invalid reversal'; keys=@('GAME_ACTION','GAME_UP'); duration=1000; reverse=950; expected='invalid_request' },
    @{ name='excess duration'; keys=@('GAME_ACTION','GAME_UP'); duration=15001; expected='invalid_request' }
)
foreach ($case in $cases) {
    $payload = @{ direction='keys'; keys=$case.keys; duration_ms=$case.duration; expect_body_state='climb'; ladder_vob_id='w0-v0' }
    if ($case.ContainsKey('reverse')) { $payload.ladder_reverse_after_ms = $case.reverse }
    $raw = & $client -GameRoot $root -Command player_move -PayloadJson ($payload | ConvertTo-Json -Compress) -TimeoutSeconds 10
    $result = $raw | ConvertFrom-Json
    if ($result.ok -or $result.error_code -ne $case.expected) {
        throw "Unexpected result for $($case.name): $raw"
    }
    Write-Output "PASS $($case.name)"
}

$raw = & $client -GameRoot $root -Command player_state -PayloadJson '{"include_ledge_probe":"yes"}' -TimeoutSeconds 10
$result = $raw | ConvertFrom-Json
if ($result.ok -or $result.error_code -ne 'invalid_request') {
    throw "Unexpected ledge probe validation result: $raw"
}
Write-Output 'PASS invalid ledge probe flag'

foreach ($case in @(
    @{ name='invalid animation flag'; command='player_move'; payload=@{direction='forward';include_ledge_animation='yes'} },
    @{ name='invalid native jump mode'; command='player_move'; payload=@{direction='jump_forward';native_jump='invalid'} },
    @{ name='native jump on another direction'; command='player_move'; payload=@{direction='forward';native_jump='standing'} }
    @{ name='pause without ladder'; command='player_move'; payload=@{direction='forward';ladder_pause_after_ms=200;ladder_pause_ms=200} }
)) {
    $raw = & $client -GameRoot $root -Command $case.command -PayloadJson ($case.payload | ConvertTo-Json -Compress) -TimeoutSeconds 10
    $result = $raw | ConvertFrom-Json
    if ($result.ok -or $result.error_code -ne 'invalid_request') {
        throw "Unexpected result for $($case.name): $raw"
    }
    Write-Output "PASS $($case.name)"
}
