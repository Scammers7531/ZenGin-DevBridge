[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$GameRoot,
    [Parameter(Mandatory=$true)][string]$OutputPath,
    [ValidateRange(1,30)][int]$PollSeconds = 2
)
$ErrorActionPreference = 'Stop'
$client = Join-Path $PSScriptRoot 'Query-DevBridge.ps1'
$output = [IO.Path]::GetFullPath($OutputPath)
if (Test-Path -LiteralPath $output) { throw 'Output file already exists; choose a new path.' }
$parent = Split-Path -Parent $output
if (-not (Test-Path -LiteralPath $parent -PathType Container)) { throw 'Output directory does not exist.' }
$root = [IO.Path]::GetFullPath($GameRoot)
if (-not (Test-Path -LiteralPath (Join-Path $root 'System\Gothic2.exe') -PathType Leaf)) {
    throw 'GameRoot does not contain System\Gothic2.exe.'
}
if ([Console]::IsInputRedirected) {
    throw 'Run this recorder from an interactive PowerShell console so Enter can stop the session safely.'
}
function Request([string]$command, [string]$payload) {
    $safeClient = $client.Replace("'", "''")
    $safeRoot = $root.Replace("'", "''")
    $safeCommand = $command.Replace("'", "''")
    $script = "& '$safeClient' -Command '$safeCommand' -GameRoot '$safeRoot' -TimeoutSeconds 15"
    if ($payload) {
        $encodedPayload = [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($payload))
        $script += " -PayloadJson ([Text.Encoding]::UTF8.GetString([Convert]::FromBase64String('$encodedPayload')))"
    }
    $encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($script))
    $raw = & powershell.exe -NoProfile -ExecutionPolicy Bypass -EncodedCommand $encoded
    if ($LASTEXITCODE -ne 0) { throw "Request $command failed (exit $LASTEXITCODE): $raw" }
    $response = $raw | ConvertFrom-Json
    if (-not $response.ok) { throw "Request $command returned an error: $raw" }
    return $response
}
$writer = $null
$started = $false
$cursor = [long]0
$lost = $false
$traceSamples = 0
try {
    $gameState = Request 'game_state' ''
    if (-not $gameState.game_running -or -not $gameState.player_ready -or
        -not $gameState.normal_control_likely_available) {
        $blockers = @($gameState.control_blockers) -join ', '
        if ([string]::IsNullOrWhiteSpace($blockers)) { $blockers = 'game or player state is not controllable' }
        $stateDetails = @("player_movement_locked=$($gameState.player_movement_locked)")
        if (@($gameState.control_blockers) -contains 'dialogue') {
            try {
                $dialogueState = Request 'dialogue_state' ''
                if ($dialogueState.available) {
                    $stateDetails += @(
                        "dialogue_manager_active=$($dialogueState.manager_active)",
                        "dialogue_view_visible=$($dialogueState.conversation_view_visible)",
                        "dialogue_waiting_for_end=$($dialogueState.waiting_for_end)",
                        "dialogue_waiting_for_script=$($dialogueState.waiting_for_script)",
                        "dialogue_waiting_for_selection=$($dialogueState.waiting_for_selection)",
                        "dialogue_status_view_active=$($dialogueState.status_view_active)",
                        "dialogue_choice_view_active=$($dialogueState.choice_view_active)"
                    )
                }
            } catch {
                $stateDetails += 'dialogue_state_query=unavailable'
            }
        }
        throw "Load a controllable in-game save before recording. Current blockers: $blockers. State: $($stateDetails -join '; ')"
    }
    $existing = Request 'events_read' '{"after_id":0,"limit":1}'
    if ($existing.recording) { throw 'Another event recording is active; stop it before starting this session.' }
    $writer = [IO.StreamWriter]::new([IO.FileStream]::new($output,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read),[Text.UTF8Encoding]::new($false))
    $writer.AutoFlush = $true
    $start = Request 'events_start' '{"capacity":2048,"combat_trace":true}'
    $started = $true
    if (-not $start.combat_trace_enabled) { throw 'Combat tracing was not enabled.' }
    $cursor = [long]$start.cursor
    $writer.WriteLine((@{record='start'; response=$start} | ConvertTo-Json -Compress -Depth 30))
    Write-Host 'Nagrywanie aktywne. Wróć do gry i wykonaj pojedynek. Aby zakończyć, wróć do tego okna i naciśnij Enter.'
    $finish = $false
    while (-not $finish) {
        $deadline = [DateTime]::UtcNow.AddSeconds($PollSeconds)
        do {
            if ([Console]::KeyAvailable) {
                $key = [Console]::ReadKey($true)
                if ($key.Key -eq [ConsoleKey]::Enter) { $finish = $true }
            }
            if (-not $finish) { Start-Sleep -Milliseconds 100 }
        } while (-not $finish -and [DateTime]::UtcNow -lt $deadline)
        if ($finish) {
            $stop = Request 'events_stop' ''
            $started = $false
            $writer.WriteLine((@{record='stop'; response=$stop} | ConvertTo-Json -Compress -Depth 30))
        }
        do {
            $payload = @{after_id=$cursor; limit=128} | ConvertTo-Json -Compress
            $page = Request 'events_read' $payload
            if (-not $finish -and -not $page.combat_trace_enabled) { throw 'The plugin disabled combat tracing.' }
            if ($page.overflow) { $lost = $true; Write-Warning 'Event buffer overflow: earlier data was lost.' }
            foreach ($event in $page.events) {
                $writer.WriteLine((@{record='event'; event=$event} | ConvertTo-Json -Compress -Depth 30))
                if ($event.type -eq 'combat.human_trace') { $traceSamples++ }
                $cursor = [long]$event.event_id
            }
        } while (@($page.events).Count -eq 128)
    }
    $writer.WriteLine((@{record='summary'; overflow_detected=$lost; last_saved_id=$cursor; combat_trace_samples=$traceSamples} | ConvertTo-Json -Compress))
    if ($lost) { Write-Warning 'Recording is incomplete due to buffer overflow.' }
    if ($traceSamples -eq 0) { Write-Warning 'Nie zapisano próbek walki; sprawdź, czy gracz miał wybrany cel podczas nagrywania.' }
    else { Write-Host "Zapisane próbki walki: $traceSamples" }
} finally {
    if ($started) {
        try {
            $stop = Request 'events_stop' ''
            if ($writer) { $writer.WriteLine((@{record='stop'; response=$stop; overflow_detected=$lost; last_saved_id=$cursor} | ConvertTo-Json -Compress -Depth 30)) }
        } catch { Write-Warning "Could not stop recording: $_" }
    }
    if ($writer) { $writer.Dispose() }
}
