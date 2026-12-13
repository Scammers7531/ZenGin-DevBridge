[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$TracePath,
    [Parameter(Mandatory=$true)][string]$CsvPath
)
$ErrorActionPreference = 'Stop'
$trace = [IO.Path]::GetFullPath($TracePath)
$csv = [IO.Path]::GetFullPath($CsvPath)
$csvParent = Split-Path -Parent $csv
$combatEventsCsv = Join-Path $csvParent (([IO.Path]::GetFileNameWithoutExtension($csv)) + '.combat-events.csv')
if (-not (Test-Path -LiteralPath $trace -PathType Leaf)) { throw 'TracePath must name an existing JSONL file.' }
if (Test-Path -LiteralPath $csv) { throw 'CsvPath already exists; choose a new output file.' }
if (-not (Test-Path -LiteralPath $csvParent -PathType Container)) { throw 'CsvPath parent directory does not exist.' }
if (Test-Path -LiteralPath $combatEventsCsv) { throw 'Combat-events CSV already exists; choose a new output basename.' }

$records = [Collections.Generic.List[object]]::new()
$lineNumber = 0
foreach ($line in [IO.File]::ReadLines($trace)) {
    $lineNumber++
    if ([string]::IsNullOrWhiteSpace($line)) { continue }
    try { $records.Add(($line | ConvertFrom-Json)) }
    catch { throw "Invalid JSONL at line $lineNumber`: $_" }
}
$start = $records | Where-Object { $_.record -eq 'start' } | Select-Object -First 1
$end = $records | Where-Object { $_.record -eq 'summary' } | Select-Object -Last 1
if (-not $start -or -not $start.response.combat_trace_enabled) { throw 'Trace has no successful combat-trace start record.' }
$samples = @($records | Where-Object { $_.record -eq 'event' -and $_.event.type -eq 'combat.human_trace' })
if ($samples.Count -eq 0) { throw 'Trace contains no combat.human_trace samples.' }

function VectorPart($vector, [int]$index) {
    if ($null -eq $vector -or $vector.Count -le $index) { return $null }
    return $vector[$index]
}
function AnimationNames($animations) {
    if ($null -eq $animations) { return '' }
    return (@($animations | ForEach-Object {
        if ($_.name) { '{0}@{1}' -f $_.name, $_.frame }
    }) -join ';')
}

$rows = [Collections.Generic.List[object]]::new()
$previous = $null
$inputTransitions = 0
foreach ($record in $samples) {
    $event = $record.event
    $d = $event.details
    if (@($d.sample_reasons) -contains 'input_transition') { $inputTransitions++ }
    $p = $d.player
    $t = $d.target
    $playerHpLoss = $null
    $targetHpLoss = $null
    $inputToCaptureMs = $null
    if ($event.qpc_frequency -gt 0 -and $event.qpc_ticks -ge $d.input_qpc_ticks) {
        $inputToCaptureMs = [math]::Round((($event.qpc_ticks - $d.input_qpc_ticks) * 1000.0) / $event.qpc_frequency, 3)
    }
    if ($previous -and $previous.target_vob_id -eq $t.vob_id) {
        $playerHpLoss = [int]$previous.player_hp - [int]$p.health
        $targetHpLoss = [int]$previous.target_hp - [int]$t.health
    }
    $row = [pscustomobject][ordered]@{
        event_id = $event.event_id
        time_unix_ms = $event.time_unix_ms
        input_qpc_ticks = $d.input_qpc_ticks
        event_qpc_ticks = $event.qpc_ticks
        qpc_frequency = $event.qpc_frequency
        input_to_capture_ms = $inputToCaptureMs
        sample_reasons = (@($d.sample_reasons) -join ';')
        input_mask = $d.input_mask
        GAME_ACTION = [bool]$d.input.GAME_ACTION
        GAME_UP = [bool]$d.input.GAME_UP
        GAME_DOWN = [bool]$d.input.GAME_DOWN
        GAME_LEFT = [bool]$d.input.GAME_LEFT
        GAME_RIGHT = [bool]$d.input.GAME_RIGHT
        GAME_STRAFELEFT = [bool]$d.input.GAME_STRAFELEFT
        GAME_STRAFERIGHT = [bool]$d.input.GAME_STRAFERIGHT
        GAME_PARADE = [bool]$d.input.GAME_PARADE
        GAME_SLOW = [bool]$d.input.GAME_SLOW
        player_x = VectorPart $p.position 0
        player_y = VectorPart $p.position 1
        player_z = VectorPart $p.position 2
        player_facing_x = VectorPart $p.forward_world 0
        player_facing_y = VectorPart $p.forward_world 1
        player_facing_z = VectorPart $p.forward_world 2
        player_hp = $p.health
        player_hp_loss_since_sample = $playerHpLoss
        player_dead_or_unconscious = $p.dead_or_unconscious
        player_fight_move_id = $p.fight_move_id
        player_defending = $p.defending
        player_weapon_mode = $p.weapon_mode_raw
        player_animation_weapon_mode = $p.animation_weapon_mode_raw
        player_fight_range = $p.fight_range
        player_body_state = $p.body_state
        player_movement_locked = $p.movement_locked
        player_animations = AnimationNames $p.animations
        target_vob_id = $t.vob_id
        target_name = $t.name
        target_x = VectorPart $t.position 0
        target_y = VectorPart $t.position 1
        target_z = VectorPart $t.position 2
        target_facing_x = VectorPart $t.forward_world 0
        target_facing_y = VectorPart $t.forward_world 1
        target_facing_z = VectorPart $t.forward_world 2
        target_hp = $t.health
        target_hp_loss_since_sample = $targetHpLoss
        target_dead_or_unconscious = $t.dead_or_unconscious
        target_fight_move_id = $t.fight_move_id
        target_defending = $t.defending
        target_weapon_mode = $t.weapon_mode_raw
        target_animation_weapon_mode = $t.animation_weapon_mode_raw
        target_fight_range = $t.fight_range
        target_body_state = $t.body_state
        target_animations = AnimationNames $t.animations
        distance = $d.distance
        sample_interval_ms = $d.sample_interval_ms
    }
    $rows.Add($row)
    $previous = $row
}
if ($PSVersionTable.PSVersion.Major -lt 6) {
    $rows | Export-Csv -LiteralPath $csv -NoTypeInformation -Encoding UTF8
} else {
    $rows | Export-Csv -LiteralPath $csv -Encoding UTF8
}
$combatEventTypes = @('combat.damage_resolved','combat.parry_effect','combat.block_observed',
    'combat.block_unconfirmed','player.damaged','player.died')
$combatEventRecords = @($records | Where-Object {
    $_.record -eq 'event' -and $_.event.type -in $combatEventTypes
})
$sampleQpc = @($samples | ForEach-Object { [long]$_.event.qpc_ticks })
$sampleIndex = -1
$combatEventRows = [Collections.Generic.List[object]]::new()
foreach ($record in $combatEventRecords) {
    $event = $record.event
    $eventQpc = if ($null -ne $event.qpc_ticks) { [long]$event.qpc_ticks } else { 0L }
    while (($sampleIndex + 1) -lt $sampleQpc.Count -and $sampleQpc[$sampleIndex + 1] -le $eventQpc) {
        $sampleIndex++
    }
    $matchedSample = $null
    $traceAgeMs = $null
    if ($sampleIndex -ge 0 -and $event.qpc_frequency -gt 0) {
        $deltaTicks = $eventQpc - $sampleQpc[$sampleIndex]
        $candidateAgeMs = ($deltaTicks * 1000.0) / [long]$event.qpc_frequency
        if ($candidateAgeMs -ge 0 -and $candidateAgeMs -le 250) {
            $matchedSample = $samples[$sampleIndex].event.details
            $traceAgeMs = [math]::Round($candidateAgeMs, 3)
        }
    }
    $combatEventRows.Add([pscustomobject][ordered]@{
        event_id = $event.event_id
        time_unix_ms = $event.time_unix_ms
        qpc_ticks = $event.qpc_ticks
        qpc_frequency = $event.qpc_frequency
        type = $event.type
        capture_mode = $event.capture_mode
        preceding_trace_event_id = if ($matchedSample) { $samples[$sampleIndex].event.event_id } else { $null }
        preceding_trace_age_ms = $traceAgeMs
        preceding_input_mask = if ($matchedSample) { $matchedSample.input_mask } else { $null }
        preceding_player_fight_move_id = if ($matchedSample) { $matchedSample.player.fight_move_id } else { $null }
        preceding_target_fight_move_id = if ($matchedSample) { $matchedSample.target.fight_move_id } else { $null }
        preceding_player_health = if ($matchedSample) { $matchedSample.player.health } else { $null }
        preceding_target_health = if ($matchedSample) { $matchedSample.target.health } else { $null }
        preceding_distance = if ($matchedSample) { $matchedSample.distance } else { $null }
        details_json = ($event.details | ConvertTo-Json -Compress -Depth 30)
    })
}
if ($combatEventRows.Count -gt 0) {
    if ($PSVersionTable.PSVersion.Major -lt 6) {
        $combatEventRows | Export-Csv -LiteralPath $combatEventsCsv -NoTypeInformation -Encoding UTF8
    } else {
        $combatEventRows | Export-Csv -LiteralPath $combatEventsCsv -Encoding UTF8
    }
}
$firstTime = [long]$samples[0].event.time_unix_ms
$lastTime = [long]$samples[-1].event.time_unix_ms
[pscustomobject]@{
    samples = $samples.Count
    input_transitions = $inputTransitions
    combat_event_rows = $combatEventRows.Count
    duration_seconds = [math]::Round([math]::Max(0, ($lastTime - $firstTime) / 1000.0), 2)
    overflow_detected = [bool]($end -and $end.overflow_detected)
    summary_record_present = [bool]$end
    csv_path = $csv
    combat_events_csv_path = if ($combatEventRows.Count -gt 0) { $combatEventsCsv } else { $null }
} | Format-List
if (-not $end) { Write-Warning 'No summary record: the capture may have been interrupted.' }
if ($end -and $end.overflow_detected) { Write-Warning 'The event buffer overflowed; the exported capture is incomplete.' }
