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
function AnimationChannelsJson($animations) {
    if ($null -eq $animations) { return '' }
    return ConvertTo-Json -InputObject @($animations) -Compress -Depth 10
}
function Export-InvariantCsv([object[]]$InputRows, [string]$Path) {
    $thread = [Threading.Thread]::CurrentThread
    $originalCulture = $thread.CurrentCulture
    $originalUiCulture = $thread.CurrentUICulture
    try {
        # Export-Csv formats numeric values with the current culture. Under cultures that
        # use a decimal comma this can produce unquoted commas inside comma-delimited fields.
        $thread.CurrentCulture = [Globalization.CultureInfo]::InvariantCulture
        $thread.CurrentUICulture = [Globalization.CultureInfo]::InvariantCulture
        if ($PSVersionTable.PSVersion.Major -lt 6) {
            $InputRows | Export-Csv -LiteralPath $Path -NoTypeInformation -Encoding UTF8
        } else {
            $InputRows | Export-Csv -LiteralPath $Path -Encoding UTF8
        }
    } finally {
        $thread.CurrentCulture = $originalCulture
        $thread.CurrentUICulture = $originalUiCulture
    }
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
    $targetSelection = $d.target_selection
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
        player_animation_channels_json = AnimationChannelsJson $p.animations
        target_vob_id = $t.vob_id
        target_name = $t.name
        target_selection_source = if ($targetSelection) { $targetSelection.source } else { $null }
        player_enemy_matches_target = if ($targetSelection) { $targetSelection.player_enemy_matches_target } else { $null }
        target_enemy_matches_player = if ($targetSelection) { $targetSelection.target_enemy_matches_player } else { $null }
        target_is_hostile_to_player = if ($targetSelection) { $targetSelection.target_is_hostile_to_player } else { $null }
        target_is_hostile_to_player_raw = if ($targetSelection) { $targetSelection.target_is_hostile_to_player_raw } else { $null }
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
        target_animation_channels_json = AnimationChannelsJson $t.animations
        distance = $d.distance
        player_can_parade_target = if ($null -ne $d.player_can_parade_target) { $d.player_can_parade_target } else { $null }
        player_can_parade_target_raw = $d.player_can_parade_target_raw
        sample_interval_ms = $d.sample_interval_ms
    }
    $rows.Add($row)
    $previous = $row
}
Export-InvariantCsv -InputRows @($rows) -Path $csv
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
    $details = $event.details
    $weapon = $details.weapon
    $eventQpc = if ($null -ne $event.qpc_ticks) { [long]$event.qpc_ticks } else { 0L }
    while (($sampleIndex + 1) -lt $sampleQpc.Count -and $sampleQpc[$sampleIndex + 1] -le $eventQpc) {
        $sampleIndex++
    }
    $matchedSample = $null
    $traceAgeMs = $null
    $followingSample = $null
    $followingTraceAgeMs = $null
    if ($sampleIndex -ge 0 -and $event.qpc_frequency -gt 0) {
        $deltaTicks = $eventQpc - $sampleQpc[$sampleIndex]
        $candidateAgeMs = ($deltaTicks * 1000.0) / [long]$event.qpc_frequency
        if ($candidateAgeMs -ge 0 -and $candidateAgeMs -le 250) {
            $matchedSample = $samples[$sampleIndex].event.details
            $traceAgeMs = [math]::Round($candidateAgeMs, 3)
        }
    }
    $followingSampleIndex = $sampleIndex + 1
    if ($followingSampleIndex -lt $sampleQpc.Count -and $event.qpc_frequency -gt 0) {
        $followingDeltaTicks = $sampleQpc[$followingSampleIndex] - $eventQpc
        $candidateFollowingAgeMs = ($followingDeltaTicks * 1000.0) / [long]$event.qpc_frequency
        if ($candidateFollowingAgeMs -ge 0 -and $candidateFollowingAgeMs -le 250) {
            $followingSample = $samples[$followingSampleIndex].event.details
            $followingTraceAgeMs = [math]::Round($candidateFollowingAgeMs, 3)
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
        preceding_trace_sample_json = if ($matchedSample) { ConvertTo-Json -InputObject $samples[$sampleIndex].event -Compress -Depth 30 } else { $null }
        following_trace_event_id = if ($followingSample) { $samples[$followingSampleIndex].event.event_id } else { $null }
        following_trace_age_ms = $followingTraceAgeMs
        following_trace_sample_json = if ($followingSample) { ConvertTo-Json -InputObject $samples[$followingSampleIndex].event -Compress -Depth 30 } else { $null }
        following_input_mask = if ($followingSample) { $followingSample.input_mask } else { $null }
        following_GAME_ACTION = if ($followingSample -and $followingSample.input) { $followingSample.input.GAME_ACTION } else { $null }
        following_GAME_PARADE = if ($followingSample -and $followingSample.input) { $followingSample.input.GAME_PARADE } else { $null }
        following_player_can_parade_target = if ($followingSample -and $null -ne $followingSample.player_can_parade_target) { $followingSample.player_can_parade_target } else { $null }
        following_player_fight_move_id = if ($followingSample) { $followingSample.player.fight_move_id } else { $null }
        following_target_fight_move_id = if ($followingSample) { $followingSample.target.fight_move_id } else { $null }
        following_player_animation_channels_json = if ($followingSample) { AnimationChannelsJson $followingSample.player.animations } else { $null }
        following_target_animation_channels_json = if ($followingSample) { AnimationChannelsJson $followingSample.target.animations } else { $null }
        preceding_input_mask = if ($matchedSample) { $matchedSample.input_mask } else { $null }
        preceding_GAME_ACTION = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_ACTION } else { $null }
        preceding_GAME_UP = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_UP } else { $null }
        preceding_GAME_DOWN = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_DOWN } else { $null }
        preceding_GAME_LEFT = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_LEFT } else { $null }
        preceding_GAME_RIGHT = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_RIGHT } else { $null }
        preceding_GAME_STRAFELEFT = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_STRAFELEFT } else { $null }
        preceding_GAME_STRAFERIGHT = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_STRAFERIGHT } else { $null }
        preceding_GAME_PARADE = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_PARADE } else { $null }
        preceding_GAME_SLOW = if ($matchedSample -and $matchedSample.input) { $matchedSample.input.GAME_SLOW } else { $null }
        preceding_target_selection_source = if ($matchedSample -and $matchedSample.target_selection) { $matchedSample.target_selection.source } else { $null }
        preceding_player_can_parade_target = if ($matchedSample -and $null -ne $matchedSample.player_can_parade_target) { $matchedSample.player_can_parade_target } else { $null }
        preceding_player_defending = if ($matchedSample) { $matchedSample.player.defending } else { $null }
        preceding_target_defending = if ($matchedSample) { $matchedSample.target.defending } else { $null }
        preceding_player_fight_move_id = if ($matchedSample) { $matchedSample.player.fight_move_id } else { $null }
        preceding_target_fight_move_id = if ($matchedSample) { $matchedSample.target.fight_move_id } else { $null }
        preceding_player_animation_channels_json = if ($matchedSample) { AnimationChannelsJson $matchedSample.player.animations } else { $null }
        preceding_target_animation_channels_json = if ($matchedSample) { AnimationChannelsJson $matchedSample.target.animations } else { $null }
        preceding_player_health = if ($matchedSample) { $matchedSample.player.health } else { $null }
        preceding_target_health = if ($matchedSample) { $matchedSample.target.health } else { $null }
        preceding_distance = if ($matchedSample) { $matchedSample.distance } else { $null }
        attacker_vob_id = $details.attacker_vob_id
        attacker_name = $details.attacker_name
        attacker_fight_move_id = $details.attacker_fight_move_id
        victim_vob_id = $details.victim_vob_id
        victim_name = $details.victim_name
        victim_is_player = $details.victim_is_player
        health_before = $details.health_before
        health_after = $details.health_after
        actual_hp_loss = $details.actual_hp_loss
        hp_loss_confirmed = $details.hp_loss_confirmed
        engine_damage_total = $details.engine_damage_total
        engine_damage_effective = $details.engine_damage_effective
        damage_mode = $details.damage_mode
        weapon_mode = $details.weapon_mode
        weapon_name = if ($weapon) { $weapon.name } else { $null }
        weapon_instance = if ($weapon) { $weapon.instance } else { $null }
        attacker_distance_at_resolution = $details.attacker_distance_at_resolution
        victim_defending_before_damage = $details.victim_defending_before_damage
        victim_defending_at_resolution = $details.victim_defending_at_resolution
        victim_can_parade_attacker_before_damage = $details.victim_can_parade_attacker_before_damage
        victim_fight_move_before_damage = $details.victim_fight_move_before_damage
        victim_fight_move_id = $details.victim_fight_move_id
        dead_after = $details.dead_after
        unconscious_after = $details.unconscious_after
        details_json = ($event.details | ConvertTo-Json -Compress -Depth 30)
    })
}
if ($combatEventRows.Count -gt 0) {
    Export-InvariantCsv -InputRows @($combatEventRows) -Path $combatEventsCsv
}
$firstTime = [long]$samples[0].event.time_unix_ms
$lastTime = [long]$samples[-1].event.time_unix_ms
$playerAttackInputSamples = @($samples | Where-Object { $_.event.details.input.GAME_ACTION }).Count
$paradeInputSamples = @($samples | Where-Object { $_.event.details.input.GAME_PARADE }).Count
$strafeInputSamples = @($samples | Where-Object {
    $_.event.details.input.GAME_STRAFELEFT -or $_.event.details.input.GAME_STRAFERIGHT
}).Count
$playerHpLossSamples = @($rows | Where-Object { $null -ne $_.player_hp_loss_since_sample -and $_.player_hp_loss_since_sample -gt 0 }).Count
$targetHpLossSamples = @($rows | Where-Object { $null -ne $_.target_hp_loss_since_sample -and $_.target_hp_loss_since_sample -gt 0 }).Count
$distinctTargets = @($samples | ForEach-Object { $_.event.details.target.vob_id } | Where-Object { $_ } | Sort-Object -Unique).Count
$playerMoveIds = @($samples | ForEach-Object { $_.event.details.player.fight_move_id } | Where-Object { $null -ne $_ } | Sort-Object -Unique).Count
$targetMoveIds = @($samples | ForEach-Object { $_.event.details.target.fight_move_id } | Where-Object { $null -ne $_ } | Sort-Object -Unique).Count
$perTargetSummary = @($samples | Group-Object { $_.event.details.target.vob_id } | ForEach-Object {
    $targetSamples = @($_.Group)
    $target = $targetSamples[0].event.details.target
    $targetId = [string]$target.vob_id
    $targetRows = @($rows | Where-Object { $_.target_vob_id -eq $targetId })
    $targetFirstTime = [long]$targetSamples[0].event.time_unix_ms
    $targetLastTime = [long]$targetSamples[-1].event.time_unix_ms
    [pscustomobject][ordered]@{
        target_name = $target.name
        target_vob_id = $targetId
        samples = $targetSamples.Count
        observed_span_seconds = [math]::Round([math]::Max(0, ($targetLastTime - $targetFirstTime) / 1000.0), 2)
        initial_hp = $target.health
        final_sampled_hp = $targetSamples[-1].event.details.target.health
        dead_or_unconscious_samples = @($targetSamples | Where-Object {
            $_.event.details.target.dead_or_unconscious -eq $true
        }).Count
        player_enemy_selected_samples = @($targetSamples | Where-Object {
            $_.event.details.target_selection.source -eq 'player_enemy'
        }).Count
        focus_selected_samples = @($targetSamples | Where-Object {
            $_.event.details.target_selection.source -eq 'focus_vob'
        }).Count
        target_enemy_relation_samples = @($targetSamples | Where-Object {
            $_.event.details.target_selection.target_enemy_matches_player -eq $true
        }).Count
        hostile_to_player_samples = @($targetSamples | Where-Object {
            $_.event.details.target_selection.target_is_hostile_to_player -eq $true
        }).Count
        attack_input_samples = @($targetSamples | Where-Object { $_.event.details.input.GAME_ACTION }).Count
        parade_input_samples = @($targetSamples | Where-Object { $_.event.details.input.GAME_PARADE }).Count
        strafe_input_samples = @($targetSamples | Where-Object {
            $_.event.details.input.GAME_STRAFELEFT -or $_.event.details.input.GAME_STRAFERIGHT
        }).Count
        can_parade_available_samples = @($targetSamples | Where-Object {
            $_.event.details.player_can_parade_target -eq $true
        }).Count
        can_parade_unavailable_samples = @($targetSamples | Where-Object {
            $_.event.details.player_can_parade_target -eq $false
        }).Count
        can_parade_unknown_samples = @($targetSamples | Where-Object {
            $null -eq $_.event.details.player_can_parade_target
        }).Count
        hp_loss_samples = @($targetRows | Where-Object {
            $null -ne $_.target_hp_loss_since_sample -and $_.target_hp_loss_since_sample -gt 0
        }).Count
        distinct_player_fight_moves = @($targetSamples | ForEach-Object {
            $_.event.details.player.fight_move_id
        } | Where-Object { $null -ne $_ } | Sort-Object -Unique).Count
        distinct_target_fight_moves = @($targetSamples | ForEach-Object {
            $_.event.details.target.fight_move_id
        } | Where-Object { $null -ne $_ } | Sort-Object -Unique).Count
    }
})
[pscustomobject]@{
    samples = $samples.Count
    input_transitions = $inputTransitions
    player_attack_input_samples = $playerAttackInputSamples
    parade_input_samples = $paradeInputSamples
    strafe_input_samples = $strafeInputSamples
    player_hp_loss_samples = $playerHpLossSamples
    target_hp_loss_samples = $targetHpLossSamples
    distinct_targets = $distinctTargets
    distinct_player_fight_moves = $playerMoveIds
    distinct_target_fight_moves = $targetMoveIds
    combat_event_rows = $combatEventRows.Count
    duration_seconds = [math]::Round([math]::Max(0, ($lastTime - $firstTime) / 1000.0), 2)
    overflow_detected = [bool]($end -and $end.overflow_detected)
    summary_record_present = [bool]$end
    csv_path = $csv
    combat_events_csv_path = if ($combatEventRows.Count -gt 0) { $combatEventsCsv } else { $null }
} | Format-List
Write-Host 'Per-target trace coverage (sampled values; observed span is not fight duration):'
$perTargetSummary | Format-Table -AutoSize
if (-not $end) { Write-Warning 'No summary record: the capture may have been interrupted.' }
if ($end -and $end.overflow_detected) { Write-Warning 'The event buffer overflowed; the exported capture is incomplete.' }
if ($playerAttackInputSamples -eq 0) { Write-Warning 'No GAME_ACTION input was sampled; verify that an attack input was included in the recording.' }
if ($targetHpLossSamples -eq 0 -and $playerHpLossSamples -eq 0) {
    Write-Warning 'No HP loss was observed between trace samples; this can describe misses or a non-combat capture. Check combat events and the game recording.'
}
