[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$SequencePath,
    [string]$ClientScript = (Join-Path $PSScriptRoot 'Query-DevBridge.ps1'),
    [string]$GameRoot,
    [string]$ExchangeDirectory,
    [string]$ResultPath,
    [string]$CancelFile,
    [switch]$AllowMutations,
    [switch]$BaselineRestored,
    [switch]$ValidateOnly,
    [string]$ParametersJson,
    [string]$CheckpointPath,
    [switch]$Resume,
    [string]$StopAfterStep,
    [string]$SummaryPath
)

$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'DevBridge.TestArtifacts.psm1') -Force
$script:SupportedCommands = @(
    'ping','vob','raycast','raycast_batch','surface_grid','scenario_start','scenario_status',
    'camera_get','camera_set','camera_restore','vob_search','vob_hierarchy','npc_search','npc_inspect',
    'player_state','player_collision','waypoint_search','waypoint_inspect','waynet_nearest',
    'waynet_local_graph','waynet_check','waynet_route','daedalus_search','daedalus_read','mover_inspect',
    'trigger_search','trigger_inspect','mob_inspect','lock_state','trade_state','trade_items','trade_transfer','trade_commit','trade_cancel',
    'player_teleport','player_turn','player_move','player_walk_to','player_navigate','screenshot','monitor','game_state',
    'menu_state','menu_list','menu_select','menu_open','menu_back','save_list','save_inspect','save_create',
    'save_load','save_status','dialogue_state','dialogue_choices','dialogue_select','dialogue_advance',
    'dialogue_history','npc_interact','vob_focus','vob_interact','item_pickup','inventory_list',
    'inventory_use','inventory_equip','inventory_unequip','item_drop','journal_read','events_start','events_read','events_stop',
    'combat_state','damage_history','weapon_draw','weapon_sheath','combat_attack','combat_block',
    'combat_dodge','combat_engage','combat_status','combat_cancel','test_setup','visual_diagnostics','audio_diagnostics','resource_diagnostics','script_trace'
)
$script:ReadOnlyCommands = @(
    'ping','vob','raycast','raycast_batch','surface_grid','scenario_status','camera_get','vob_search','vob_hierarchy',
    'npc_search','npc_inspect','player_state','player_collision','waypoint_search','waypoint_inspect','waynet_nearest',
    'waynet_local_graph','waynet_check','waynet_route','daedalus_search','daedalus_read','mover_inspect','trigger_search',
    'trigger_inspect','mob_inspect','lock_state','trade_state','trade_items','game_state','menu_state','menu_list','save_list',
    'save_inspect','save_status','dialogue_state','dialogue_choices','dialogue_history','inventory_list','journal_read',
    'events_read','combat_state','damage_history','combat_status','visual_diagnostics','audio_diagnostics','resource_diagnostics'
)
$script:MutatingCommands = @($script:SupportedCommands | Where-Object { $_ -notin $script:ReadOnlyCommands })
function Test-StepMutates($Step) {
    if ($Step.command -eq 'test_setup' -and $Step.payload -is [System.Collections.IDictionary] -and $Step.payload.action -eq 'status') { return $false }
    if ($Step.command -eq 'monitor' -and $Step.payload -is [System.Collections.IDictionary] -and
        $Step.payload.action -is [string] -and $Step.payload.action -cin @('read','status')) { return $false }
    return ([string]$Step.command -notin $script:ReadOnlyCommands)
}
$script:WaitForCommands = @(
    'ping','game_state','menu_state','player_state','player_collision','npc_search','npc_inspect',
    'inventory_list','combat_state','combat_status','damage_history','events_read','dialogue_state',
    'dialogue_choices','trade_state','trade_items','mover_inspect','trigger_search','trigger_inspect','mob_inspect',
    'lock_state','save_status','visual_diagnostics','audio_diagnostics','resource_diagnostics'
)
$script:UnavailableErrors = @('capability_disabled','game_not_running','world_unavailable','player_unavailable')


$script:ParameterNamePattern = '^[A-Za-z_][A-Za-z0-9_]{0,31}$'

function ConvertTo-ParameterValue($Default, [string]$Raw, [string]$Name) {
    if ($Raw.Length -gt 200) { throw "Parameter '$Name' override is too long." }
    if ($Default -is [bool]) {
        $parsed = $false
        if (-not [bool]::TryParse($Raw, [ref]$parsed)) { throw "Parameter '$Name' must be true or false." }
        return $parsed
    }
    if ($Default -is [int] -or $Default -is [long]) {
        $parsed = [long]0
        if (-not [long]::TryParse($Raw, [Globalization.NumberStyles]::Integer, [Globalization.CultureInfo]::InvariantCulture, [ref]$parsed)) {
            throw "Parameter '$Name' must be an integer."
        }
        return $parsed
    }
    if ($Default -is [double]) {
        $parsed = [double]0
        if (-not [double]::TryParse($Raw, [Globalization.NumberStyles]::Float, [Globalization.CultureInfo]::InvariantCulture, [ref]$parsed)) {
            throw "Parameter '$Name' must be a number."
        }
        return $parsed
    }
    return $Raw
}

function Expand-ParameterValue($Value, [hashtable]$Values) {
    if ($Value -is [string]) {
        $whole = [regex]::Match($Value, '^\$\{([A-Za-z_][A-Za-z0-9_]{0,31})\}$')
        if ($whole.Success) {
            if (-not $Values.ContainsKey($whole.Groups[1].Value)) { throw "Unknown parameter reference '$Value'." }
            return ,$Values[$whole.Groups[1].Value]
        }
        $expanded = [regex]::Replace($Value, '\$\{([A-Za-z_][A-Za-z0-9_]{0,31})\}', {
            param($match)
            $name = $match.Groups[1].Value
            if (-not $Values.ContainsKey($name)) { throw "Unknown parameter reference '`${$name}'." }
            [string]([Convert]::ToString($Values[$name], [Globalization.CultureInfo]::InvariantCulture))
        })
        if ($expanded.Contains('${')) { throw "Unresolved parameter reference in '$Value'." }
        return $expanded
    }
    if ($Value -is [System.Collections.IDictionary]) {
        $copy = [ordered]@{}
        foreach ($key in $Value.psbase.Keys) {
            if (([string]$key).Contains('${')) { throw 'Parameter references are not allowed in property names.' }
            $copy[$key] = Expand-ParameterValue $Value[$key] $Values
        }
        return $copy
    }
    if ($Value -is [array]) {
        $items = @(); foreach ($item in $Value) { $items += ,(Expand-ParameterValue $item $Values) }
        return ,$items
    }
    return $Value
}

function Resolve-SequenceParameters($Sequence, $Overrides) {
    $values = @{}
    if ($Sequence.Contains('parameters')) {
        $defs = $Sequence.parameters
        if ($defs -isnot [System.Collections.IDictionary] -or $defs.Count -gt 32) { throw 'parameters must be an object with at most 32 entries.' }
        foreach ($name in $defs.psbase.Keys) {
            if ([string]$name -notmatch $script:ParameterNamePattern) { throw "Invalid parameter name: $name" }
            $default = $defs[$name]
            if ($default -isnot [string] -and $default -isnot [bool] -and $default -isnot [int] -and $default -isnot [long] -and $default -isnot [double]) {
                throw "Parameter '$name' default must be a string, number, or boolean."
            }
            if ($default -is [string] -and $default.Length -gt 200) { throw "Parameter '$name' default is too long." }
            $values[[string]$name] = $default
        }
    }
    if ($Overrides) {
        foreach ($name in $Overrides.psbase.Keys) {
            if (-not $values.ContainsKey([string]$name)) { throw "Unknown parameter override: $name" }
            $values[[string]$name] = ConvertTo-ParameterValue $values[[string]$name] ([string]$Overrides[$name]) ([string]$name)
        }
    }
    $lists = @('steps'); if ($Sequence.Contains('cleanup_steps')) { $lists += 'cleanup_steps' }
    foreach ($listName in $lists) {
        if ($Sequence[$listName] -isnot [array]) { continue }
        foreach ($step in $Sequence[$listName]) {
            if ($step -isnot [System.Collections.IDictionary]) { continue }
            if (([string]$step.id).Contains('${') -or ([string]$step.command).Contains('${')) {
                throw 'Parameter references are not allowed in step id or command.'
            }
            foreach ($field in @('payload','assertions','run_if','wait_for','expect_error_code')) {
                if ($step.Contains($field)) { $step[$field] = Expand-ParameterValue $step[$field] $values }
            }
        }
    }
    return $values
}

function Test-RunIfDefinition($Condition, $PriorIds, [string]$StepId, [int]$Depth) {
    if ($Condition -isnot [System.Collections.IDictionary]) { throw "run_if for '$StepId' must be an object." }
    if ($Condition.Contains('all') -or $Condition.Contains('any')) {
        if ($Depth -ge 2) { throw "run_if for '$StepId' is nested too deeply." }
        if ($Condition.Count -ne 1) { throw "run_if all/any for '$StepId' must be the only property." }
        $key = if ($Condition.Contains('all')) { 'all' } else { 'any' }
        $items = $Condition[$key]
        if ($items -isnot [array] -or $items.Count -lt 1 -or $items.Count -gt 8) { throw "run_if $key for '$StepId' needs 1 to 8 conditions." }
        foreach ($item in $items) { Test-RunIfDefinition $item $PriorIds $StepId ($Depth + 1) }
        return
    }
    if ([string]$Condition.step -notin $PriorIds -or [string]::IsNullOrWhiteSpace([string]$Condition.path)) {
        throw "run_if for '$StepId' must reference a prior step and a response path."
    }
    $operators = @('equals','not_equals','greater_than','less_than','contains','exists','truthy')
    foreach ($key in $Condition.psbase.Keys) { if ($key -notin (@('step','path') + $operators)) { throw "Unsupported run_if property '$key' in '$StepId'." } }
    $selected = @($operators | Where-Object { $Condition.Contains($_) })
    if ($selected.Count -ne 1) { throw "run_if for '$StepId' must specify exactly one operator." }
    $assertion = [ordered]@{ path=$Condition.path; ($selected[0])=$Condition[$selected[0]] }
    Test-AssertionDefinition $assertion $PriorIds $StepId
}

function Test-AssertionDefinition($Assertion, $PriorIds, [string]$StepId) {
    if ($Assertion -isnot [System.Collections.IDictionary] -or $Assertion.path -isnot [string] -or
        $Assertion.path.Length -gt 256 -or $Assertion.path -notmatch '^[A-Za-z_][A-Za-z0-9_-]*(?:\[\d{1,6}\]|\.[A-Za-z_][A-Za-z0-9_-]*)*$') {
        throw "Invalid assertion path in '$StepId'."
    }
    $operators = @('equals','not_equals','greater_than','less_than','contains','exists','truthy','approximately','changed_from')
    foreach ($key in $Assertion.psbase.Keys) { if ($key -notin (@('path') + $operators)) { throw "Unsupported assertion property '$key' in '$StepId'." } }
    $selected = @($operators | Where-Object { $Assertion.Contains($_) })
    if ($selected.Count -ne 1) { throw "Assertion in '$StepId' must specify exactly one operator." }
    $operator = $selected[0]; $value = $Assertion[$operator]
    if ($operator -in @('exists','truthy') -and $value -isnot [bool]) { throw "$operator requires a JSON boolean." }
    if ($operator -in @('greater_than','less_than') -and -not (Test-JsonNumber $value)) { throw "$operator requires a finite JSON number." }
    if ($operator -eq 'approximately') {
        if ($value -isnot [System.Collections.IDictionary] -or $value.Count -ne 2 -or
            -not (Test-JsonNumber $value.value) -or -not (Test-JsonNumber $value.tolerance) -or $value.tolerance -lt 0) {
            throw 'approximately requires finite numeric value and nonnegative tolerance.'
        }
    }
    if ($operator -eq 'changed_from') { Test-ResponseReference ([string]$value) $PriorIds $StepId }
}

function Test-ResponseReference([string]$Reference, $PriorIds, [string]$StepId) {
    $separator = $Reference.IndexOf('.')
    if ($separator -lt 1 -or $Reference.Substring(0,$separator) -notin $PriorIds) {
        throw "Invalid or forward response reference '$Reference' in '$StepId'."
    }
    $path = $Reference.Substring($separator+1)
    if ($path.Length -gt 256 -or $path -notmatch '^[A-Za-z_][A-Za-z0-9_-]*(?:\[\d{1,6}\]|\.[A-Za-z_][A-Za-z0-9_-]*)*$') {
        throw "Invalid response path '$Reference' in '$StepId'."
    }
}

function Test-PayloadReferences($Value, $PriorIds, [string]$StepId, [int]$Depth = 0) {
    if ($Depth -gt 32) { throw "Payload is nested too deeply in '$StepId'." }
    if ($Value -is [System.Collections.IDictionary]) {
        if ($Value.Contains('$ref')) {
            if ($Value.Count -ne 1 -or $Value['$ref'] -isnot [string]) { throw "Invalid response reference in '$StepId'." }
            Test-ResponseReference $Value['$ref'] $PriorIds $StepId
        } else {
            foreach ($key in $Value.psbase.Keys) { Test-PayloadReferences $Value[$key] $PriorIds $StepId ($Depth+1) }
        }
    } elseif ($Value -is [array]) {
        foreach ($item in $Value) { Test-PayloadReferences $item $PriorIds $StepId ($Depth+1) }
    }
}

function Test-PayloadEnvelope($Payload, [string]$StepId) {
    if ($Payload -isnot [System.Collections.IDictionary]) { return }
    if ($Payload.Contains('$ref')) { throw "Payload in '$StepId' must have explicit fields." }
    foreach ($key in $Payload.psbase.Keys) {
        if ($key -in @('id','command','protocol_version','expires_at_unix_ms')) {
            throw "Payload in '$StepId' cannot replace the request envelope."
        }
    }
}

function Read-Sequence([string]$Path, $Overrides) {
    $resolved = [IO.Path]::GetFullPath($Path)
    if (-not (Test-Path -LiteralPath $resolved -PathType Leaf)) { throw "Sequence file not found: $resolved" }
    if ((Get-Item -LiteralPath $resolved).Length -gt 131072) { throw 'Sequence exceeds 128 KiB.' }
    try { $sequence = Read-DevBridgeArtifact $resolved }
    catch { throw "Sequence is not valid JSON: $($_.Exception.Message)" }
    if ($sequence -isnot [System.Collections.IDictionary]) { throw 'Sequence root must be a JSON object.' }
    $rootKeys = @('sequence_version','name','description','max_duration_seconds','requires_mutations','steps','parameters','repeat','cleanup_steps','required_world','initial_save_slot')
    foreach ($key in $sequence.psbase.Keys) { if ($key -notin $rootKeys) { throw "Unsupported sequence property: $key" } }
    if (($sequence.sequence_version -isnot [int] -and $sequence.sequence_version -isnot [long]) -or $sequence.sequence_version -notin @(1, 2)) { throw 'sequence_version must be 1 or 2.' }
    $isV2 = $sequence.sequence_version -eq 2
    foreach ($v2Key in @('parameters','repeat','cleanup_steps','required_world','initial_save_slot')) {
        if ($sequence.Contains($v2Key) -and -not $isV2) { throw "$v2Key requires sequence_version 2." }
    }
    if ($sequence.Contains('required_world') -and ($sequence.required_world -isnot [string] -or [string]::IsNullOrWhiteSpace($sequence.required_world) -or $sequence.required_world.Length -gt 128)) {
        throw 'required_world must be a nonempty string of at most 128 characters.'
    }
    if ($sequence.Contains('initial_save_slot') -and (($sequence.initial_save_slot -isnot [int] -and $sequence.initial_save_slot -isnot [long]) -or $sequence.initial_save_slot -lt 0 -or $sequence.initial_save_slot -gt 999)) {
        throw 'initial_save_slot must be an integer from 0 to 999.'
    }
    $repeatCount = 1; $repeatStopOnFailure = $false
    if ($sequence.Contains('repeat')) {
        $repeat = $sequence.repeat
        if ($repeat -isnot [System.Collections.IDictionary]) { throw 'repeat must be an object.' }
        foreach ($key in $repeat.psbase.Keys) { if ($key -notin @('count','stop_on_failure')) { throw "Unsupported repeat property: $key" } }
        if ($repeat.count -isnot [int] -and $repeat.count -isnot [long]) { throw 'repeat.count must be an integer.' }
        if ($repeat.count -lt 1 -or $repeat.count -gt 20) { throw 'repeat.count must be between 1 and 20.' }
        if ($repeat.Contains('stop_on_failure') -and $repeat.stop_on_failure -isnot [bool]) { throw 'repeat.stop_on_failure must be a JSON boolean.' }
        $repeatCount = [int]$repeat.count
        if ($repeat.Contains('stop_on_failure')) { $repeatStopOnFailure = [bool]$repeat.stop_on_failure }
    }
    $resolvedParameters = @{}
    if ($isV2) {
        if ($sequence.steps -is [array]) { $resolvedParameters = Resolve-SequenceParameters $sequence $Overrides }
    } elseif ($Overrides -and $Overrides.Count -gt 0) { throw 'Parameter overrides require sequence_version 2.' }
    $cleanupSteps = @()
    if ($sequence.Contains('cleanup_steps')) {
        if ($sequence.cleanup_steps -isnot [array] -or $sequence.cleanup_steps.Count -gt 16) { throw 'cleanup_steps must be an array of at most 16 entries.' }
        $cleanupSteps = @($sequence.cleanup_steps)
    }
    if ([string]::IsNullOrWhiteSpace([string]$sequence.name) -or $sequence.name.Length -gt 100) { throw 'name must contain 1 to 100 characters.' }
    if ($sequence.max_duration_seconds -isnot [int] -and $sequence.max_duration_seconds -isnot [long]) { throw 'max_duration_seconds must be an integer.' }
    if ($sequence.max_duration_seconds -lt 1 -or $sequence.max_duration_seconds -gt 1800) { throw 'max_duration_seconds must be between 1 and 1800.' }
    if ($sequence.requires_mutations -isnot [bool]) { throw 'requires_mutations must be a JSON boolean.' }
    if ($sequence.Contains('description') -and ([string]$sequence.description).Length -gt 500) { throw 'description must contain at most 500 characters.' }
    if ($sequence.steps -isnot [array] -or $sequence.steps.Count -lt 1 -or $sequence.steps.Count -gt 64) { throw 'steps must contain between 1 and 64 entries.' }

    $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $hasMutation = $false
    foreach ($step in @($sequence.steps) + $cleanupSteps) {
        if ($step -isnot [System.Collections.IDictionary]) { throw 'Each step must be a JSON object.' }
        $stepKeys = @('id','command','timeout_seconds','payload','assertions','expect_error_code','retry_on_transport_error','continue_on_failure','run_if','wait_for','phase')
        foreach ($key in $step.psbase.Keys) { if ($key -notin $stepKeys) { throw "Unsupported property '$key' in step '$($step.id)'." } }
        if ([string]$step.id -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,47}$') { throw 'Every step needs a valid id (1 to 48 safe characters).' }
        $priorIds = @($seen)
        if (-not $seen.Add([string]$step.id)) { throw "Duplicate step id: $($step.id)" }
        if ([string]$step.command -notin $script:SupportedCommands) { throw "Unsupported command in step '$($step.id)': $($step.command)" }
        if ($step.Contains('phase')) {
            if (-not $isV2 -or $step.phase -notin @('prepare','precheck','action','verify','cleanup')) { throw "Invalid phase in '$($step.id)'." }
            if ($step.phase -in @('precheck','verify') -and (Test-StepMutates $step)) {
                throw "Phase '$($step.phase)' requires a read-only command in '$($step.id)'."
            }
        }
        if ($step.timeout_seconds -isnot [int] -and $step.timeout_seconds -isnot [long]) { throw "timeout_seconds for '$($step.id)' must be an integer." }
        if ($step.timeout_seconds -lt 1 -or $step.timeout_seconds -gt 120) { throw "timeout_seconds for '$($step.id)' must be between 1 and 120." }
        $retries = 0
        if ($step.Contains('retry_on_transport_error')) { $retries = $step.retry_on_transport_error }
        if ($retries -isnot [int] -and $retries -isnot [long]) { throw "retry_on_transport_error for '$($step.id)' must be an integer." }
        if ($retries -lt 0 -or $retries -gt 2) { throw "retry_on_transport_error for '$($step.id)' must be between 0 and 2." }
        if ($retries -gt 0 -and (Test-StepMutates $step)) { throw "Mutating step '$($step.id)' cannot be retried automatically." }
        if ($step.Contains('payload') -and $step.payload -isnot [System.Collections.IDictionary]) { throw "payload for '$($step.id)' must be a JSON object." }
        if ($step.Contains('payload')) {
            Test-PayloadEnvelope $step.payload ([string]$step.id)
            Test-PayloadReferences $step.payload $priorIds ([string]$step.id)
        }
        if ($isV2 -and $step.command -eq 'test_setup' -and $step.payload.action -eq 'remove_item' -and $step.payload.confirm_remove -ne $true) {
            throw "Removing items in '$($step.id)' requires confirm_remove:true."
        }
        if ($step.Contains('assertions') -and $step.assertions -isnot [array]) { throw "assertions for '$($step.id)' must be an array." }
        if ($step.Contains('assertions')) {
            if ($step.assertions.Count -gt 16) { throw 'At most 16 assertions are allowed per step.' }
            foreach ($assertion in $step.assertions) { Test-AssertionDefinition $assertion $priorIds ([string]$step.id) }
        }
        if ($step.Contains('wait_for')) {
            $wait = $step.wait_for
            if ($wait -isnot [System.Collections.IDictionary]) { throw "wait_for for '$($step.id)' must be an object." }
            foreach ($key in $wait.psbase.Keys) {
                if ($key -notin @('command','timeout_seconds','interval_ms','payload','assertions')) {
                    throw "Unsupported wait_for property '$key' in '$($step.id)'."
                }
            }
            if ([string]$wait.command -notin $script:WaitForCommands) {
                throw "wait_for for '$($step.id)' must use a supported read-only command."
            }
            if ($wait.timeout_seconds -isnot [int] -and $wait.timeout_seconds -isnot [long]) {
                throw "wait_for timeout_seconds for '$($step.id)' must be an integer."
            }
            if ($wait.timeout_seconds -lt 1 -or $wait.timeout_seconds -gt 120) {
                throw "wait_for timeout_seconds for '$($step.id)' must be between 1 and 120."
            }
            if ($wait.Contains('interval_ms') -and $wait.interval_ms -isnot [int] -and $wait.interval_ms -isnot [long]) {
                throw "wait_for interval_ms for '$($step.id)' must be an integer."
            }
            $intervalMs = if ($wait.Contains('interval_ms')) { [int]$wait.interval_ms } else { 250 }
            if ($intervalMs -lt 100 -or $intervalMs -gt 5000) {
                throw "wait_for interval_ms for '$($step.id)' must be between 100 and 5000."
            }
            if ($wait.Contains('payload') -and $wait.payload -isnot [System.Collections.IDictionary]) {
                throw "wait_for payload for '$($step.id)' must be an object."
            }
            if ($wait.assertions -isnot [array] -or $wait.assertions.Count -lt 1 -or $wait.assertions.Count -gt 16) {
                throw "wait_for assertions for '$($step.id)' must contain between 1 and 16 entries."
            }
            $waitIds = @($priorIds) + @([string]$step.id)
            foreach ($assertion in $wait.assertions) { Test-AssertionDefinition $assertion $waitIds ([string]$step.id) }
            if ($wait.Contains('payload')) {
                Test-PayloadEnvelope $wait.payload ([string]$step.id)
                Test-PayloadReferences $wait.payload $waitIds ([string]$step.id)
            }
        }
        if ($step.Contains('run_if')) { Test-RunIfDefinition $step.run_if $priorIds ([string]$step.id) 0 }
        if ($step.Contains('expect_error_code') -and ($step.expect_error_code -isnot [string] -or [string]::IsNullOrWhiteSpace($step.expect_error_code))) { throw "expect_error_code for '$($step.id)' must be a non-empty string." }
        if ($step.Contains('continue_on_failure') -and $step.continue_on_failure -isnot [bool]) { throw "continue_on_failure for '$($step.id)' must be a JSON boolean." }
        if (Test-StepMutates $step) { $hasMutation = $true }
    }
    if ($hasMutation -and -not $sequence.requires_mutations) { throw 'Sequence contains mutating commands but requires_mutations is false.' }
    if ($hasMutation -and $repeatCount -gt 1) { throw 'Repeat mutating sequences through a suite with a confirmed baseline restore.' }
    return [pscustomobject]@{ Sequence=$sequence; Path=$resolved; ContainsMutations=$hasMutation; RepeatCount=$repeatCount
        RepeatStopOnFailure=$repeatStopOnFailure; CleanupSteps=$cleanupSteps; Parameters=$resolvedParameters
        Sha256=(Get-FileHash -LiteralPath $resolved -Algorithm SHA256).Hash }
}

function Get-JsonPathValue($Object, [string]$Path, [ref]$Found) {
    if ($Path.Length -gt 256 -or $Path -notmatch '^[A-Za-z_][A-Za-z0-9_-]*(?:\[\d{1,6}\]|\.[A-Za-z_][A-Za-z0-9_-]*)*$') {
        $Found.Value = $false
        return $null
    }
    $tokens = [Collections.Generic.List[object]]::new()
    foreach ($match in [regex]::Matches($Path, '(?:^|\.)([^.\[\]]+)|\[(\d+)\]')) {
        if ($match.Groups[2].Success) { $tokens.Add([int]$match.Groups[2].Value) }
        else { $tokens.Add($match.Groups[1].Value) }
    }
    if ($tokens.Count -eq 0) { $Found.Value = $false; return $null }
    $value = $Object
    foreach ($token in $tokens) {
        if ($null -eq $value) { $Found.Value = $false; return $null }
        if ($token -is [int]) {
            if ($value -isnot [array] -or $token -ge $value.Count) { $Found.Value = $false; return $null }
            $value = $value[$token]
        } elseif ($value -is [System.Collections.IDictionary]) {
            if (-not $value.Contains([string]$token)) { $Found.Value = $false; return $null }
            $value = $value[[string]$token]
        } else {
            $property = $value.PSObject.Properties[[string]$token]
            if ($null -eq $property) { $Found.Value = $false; return $null }
            $value = $property.Value
        }
    }
    $Found.Value = $true
    return ,$value
}

function Test-JsonNumber($Value) {
    return (($Value -is [int] -or $Value -is [long] -or $Value -is [double] -or $Value -is [decimal]) -and
        [double]::IsFinite([double]$Value))
}

function Test-JsonEqual($Left, $Right, [int]$Depth = 0) {
    if ($Depth -gt 32) { return $false }
    if ($null -eq $Left -or $null -eq $Right) { return ($null -eq $Left -and $null -eq $Right) }
    if ((Test-JsonNumber $Left) -or (Test-JsonNumber $Right)) {
        if (-not (Test-JsonNumber $Left) -or -not (Test-JsonNumber $Right)) { return $false }
        if (($Left -is [int] -or $Left -is [long]) -and ($Right -is [int] -or $Right -is [long])) {
            return ([decimal]$Left -eq [decimal]$Right)
        }
        return ([double]$Left -eq [double]$Right)
    }
    if ($Left -is [bool] -or $Right -is [bool]) {
        return ($Left -is [bool] -and $Right -is [bool] -and $Left -eq $Right)
    }
    if ($Left -is [string] -or $Right -is [string]) {
        return ($Left -is [string] -and $Right -is [string] -and $Left -ceq $Right)
    }
    if ($Left -is [array] -or $Right -is [array]) {
        if ($Left -isnot [array] -or $Right -isnot [array] -or $Left.Count -ne $Right.Count) { return $false }
        for ($i=0; $i -lt $Left.Count; $i++) {
            if (-not (Test-JsonEqual $Left[$i] $Right[$i] ($Depth+1))) { return $false }
        }
        return $true
    }
    if ($Left -is [System.Collections.IDictionary] -or $Right -is [System.Collections.IDictionary]) {
        if ($Left -isnot [System.Collections.IDictionary] -or $Right -isnot [System.Collections.IDictionary] -or $Left.Count -ne $Right.Count) { return $false }
        foreach ($key in $Left.psbase.Keys) {
            if (-not $Right.Contains($key) -or -not (Test-JsonEqual $Left[$key] $Right[$key] ($Depth+1))) { return $false }
        }
        return $true
    }
    return $false
}

function Get-JsonTruth($Value) {
    if ($null -eq $Value) { return $false }
    if ($Value -is [bool]) { return $Value }
    if ($Value -is [string]) { return $Value.Length -gt 0 }
    if ($Value -is [array] -or $Value -is [System.Collections.IDictionary]) { return $Value.Count -gt 0 }
    if (Test-JsonNumber $Value) { return ([double]$Value -ne 0) }
    return $false
}

function Resolve-PayloadValue($Value, [hashtable]$Previous) {
    if ($Value -is [System.Collections.IDictionary]) {
        if ($Value.Count -eq 1 -and $Value.Contains('$ref')) {
            $reference = [string]$Value['$ref']
            $separator = $reference.IndexOf('.')
            if ($separator -lt 1) { throw "Invalid response reference '$reference'; expected stepId.path." }
            $stepId = $reference.Substring(0, $separator)
            $path = $reference.Substring($separator + 1)
            if (-not $Previous.ContainsKey($stepId)) { throw "Reference '$reference' points to a step that has not completed." }
            $found = $false
            $resolved = Get-JsonPathValue $Previous[$stepId] $path ([ref]$found)
            if (-not $found) { throw "Response reference '$reference' does not exist." }
            return ,$resolved
        }
        $copy = [ordered]@{}
        foreach ($key in $Value.psbase.Keys) { $copy[$key] = Resolve-PayloadValue $Value[$key] $Previous }
        return ,$copy
    }
    if ($Value -is [array]) {
        $copy = @(); foreach ($item in $Value) { $copy += ,(Resolve-PayloadValue $item $Previous) }; return ,$copy
    }
    return ,$Value
}

function Test-Assertion($Response, $Assertion, [string]$StepId, [hashtable]$Previous = @{}) {
    if ($Assertion -isnot [System.Collections.IDictionary] -or [string]::IsNullOrWhiteSpace([string]$Assertion.path)) {
        throw "Assertions for '$StepId' need a path."
    }
    $ops = @('equals','not_equals','exists','contains','greater_than','less_than','truthy','approximately','changed_from')
    foreach ($key in $Assertion.psbase.Keys) { if ($key -notin (@('path') + $ops)) { throw "Unsupported assertion property '$key' in '$StepId'." } }
    $selected = @($ops | Where-Object { $Assertion.Contains($_) })
    if ($selected.Count -ne 1) { throw "Each assertion for '$StepId' must specify exactly one supported operator." }
    $found = $false
    $actual = Get-JsonPathValue $Response ([string]$Assertion.path) ([ref]$found)
    switch ($selected[0]) {
        'approximately' {
            $comparison = $Assertion.approximately
            if ($comparison -isnot [System.Collections.IDictionary] -or -not $comparison.Contains('value') -or -not $comparison.Contains('tolerance')) { throw 'approximately requires value and tolerance.' }
            if (-not (Test-JsonNumber $comparison.value) -or -not (Test-JsonNumber $comparison.tolerance)) { throw 'approximately requires finite JSON numbers.' }
            $tolerance = [double]$comparison.tolerance
            if (-not [double]::IsFinite($tolerance) -or $tolerance -lt 0) { throw 'Invalid numeric tolerance.' }
            if (-not $found -or -not (Test-JsonNumber $actual)) { return $false }
            $number = [double]$actual; $expected = [double]$comparison.value
            return ([double]::IsFinite($number) -and [double]::IsFinite($expected) -and [Math]::Abs($number-$expected) -le $tolerance)
        }
        'changed_from' {
            $reference = [string]$Assertion.changed_from
            $separator = $reference.IndexOf('.')
            if ($separator -lt 1 -or -not $Previous.ContainsKey($reference.Substring(0,$separator))) { return $false }
            $priorFound = $false
            $prior = Get-JsonPathValue $Previous[$reference.Substring(0,$separator)] $reference.Substring($separator+1) ([ref]$priorFound)
            return ($found -and $priorFound -and -not (Test-JsonEqual $actual $prior))
        }
        'exists' {
            if ($Assertion.exists -isnot [bool]) { throw 'exists requires a JSON boolean.' }
            return ($found -eq $Assertion.exists)
        }
        'equals' {
            if (-not $found) { return $false }
            return (Test-JsonEqual $actual $Assertion.equals)
        }
        'not_equals' {
            if (-not $found) { return $false }
            return (-not (Test-JsonEqual $actual $Assertion.not_equals))
        }
        'contains' {
            if (-not $found) { return $false }
            if ($actual -is [string] -and $Assertion.contains -is [string]) { return $actual.Contains($Assertion.contains, [StringComparison]::OrdinalIgnoreCase) }
            if ($actual -is [array]) {
                foreach ($item in $actual) { if (Test-JsonEqual $item $Assertion.contains) { return $true } }
            }
            return $false
        }
        'greater_than' {
            if (-not (Test-JsonNumber $Assertion.greater_than)) { throw 'greater_than requires a finite JSON number.' }
            return ($found -and (Test-JsonNumber $actual) -and [double]$actual -gt [double]$Assertion.greater_than)
        }
        'less_than' {
            if (-not (Test-JsonNumber $Assertion.less_than)) { throw 'less_than requires a finite JSON number.' }
            return ($found -and (Test-JsonNumber $actual) -and [double]$actual -lt [double]$Assertion.less_than)
        }
        'truthy' {
            if ($Assertion.truthy -isnot [bool]) { throw 'truthy requires a JSON boolean.' }
            return ($found -and (Get-JsonTruth $actual) -eq $Assertion.truthy)
        }
    }
}

function Test-RunCondition($Condition, [hashtable]$Previous) {
    if ($Condition.Contains('all')) {
        $unknown=$false
        foreach ($item in $Condition.all) {
            $value=Test-RunCondition $item $Previous
            if ($null -eq $value) { $unknown=$true } elseif (-not $value) { return $false }
        }
        if ($unknown) { return $null }; return $true
    }
    if ($Condition.Contains('any')) {
        $unknown=$false
        foreach ($item in $Condition.any) {
            $value=Test-RunCondition $item $Previous
            if ($null -eq $value) { $unknown=$true } elseif ($value) { return $true }
        }
        if ($unknown) { return $null }; return $false
    }
    if (-not $Previous.ContainsKey([string]$Condition.step)) { return $null }
    $found=$false
    $null=Get-JsonPathValue $Previous[[string]$Condition.step] ([string]$Condition.path) ([ref]$found)
    if (-not $found -and -not $Condition.Contains('exists')) { return $null }
    $assertion = [ordered]@{ path=$Condition.path }
    foreach ($operator in @('equals','not_equals','greater_than','less_than','contains','exists','truthy')) {
        if ($Condition.Contains($operator)) { $assertion[$operator]=$Condition[$operator] }
    }
    return (Test-Assertion $Previous[[string]$Condition.step] $assertion 'run_if' $Previous)
}

function Invoke-SequenceStep($Step, [hashtable]$Previous, [string]$TempRoot, [string]$PowerShellPath, [string]$CancelSignal, [DateTime]$Deadline) {
    $payload = if ($Step.Contains('payload')) { Resolve-PayloadValue $Step.payload $Previous } else { [ordered]@{} }
    $payloadJson = ConvertTo-Json -InputObject $payload -Compress -Depth 20
    $retries = 0
    if ($Step.Contains('retry_on_transport_error')) { $retries = [int]$Step.retry_on_transport_error }
    $attemptLimit = 1 + $retries
    for ($attempt=1; $attempt -le $attemptLimit; $attempt++) {
        $responsePath = Join-Path $TempRoot ("{0}.{1}.json" -f $Step.id, $attempt)
        if ([IO.File]::Exists($responsePath)) { [IO.File]::Delete($responsePath) }
        $stopPath = $responsePath + '.cancel'
        if ([IO.File]::Exists($stopPath)) { [IO.File]::Delete($stopPath) }
        $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
        $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
        foreach ($argument in @('-NoProfile','-File',$script:ClientScript,'-Command',[string]$Step.command,
            '-TimeoutSeconds',[string]$Step.timeout_seconds,'-SaveJsonPath',$responsePath)) { [void]$start.ArgumentList.Add($argument) }
        if ($payload.Count -gt 0) { [void]$start.ArgumentList.Add('-PayloadJson'); [void]$start.ArgumentList.Add($payloadJson) }
        if ($script:ExchangeDirectory) { [void]$start.ArgumentList.Add('-ExchangeDirectory'); [void]$start.ArgumentList.Add($script:ExchangeDirectory) }
        elseif ($script:GameRoot) { [void]$start.ArgumentList.Add('-GameRoot'); [void]$start.ArgumentList.Add($script:GameRoot) }
        [void]$start.ArgumentList.Add('-CancelFile'); [void]$start.ArgumentList.Add($stopPath)
        $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
        try {
            [void]$process.Start()
            $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
            $clientDeadline = [DateTime]::UtcNow.AddSeconds(([int]$Step.timeout_seconds + 8))
            if ($Deadline -ne [DateTime]::MinValue -and $Deadline -lt $clientDeadline) { $clientDeadline = $Deadline }
            $stopReason = $null
            while (-not $process.WaitForExit(100)) {
                if ($CancelSignal -and (Test-Path -LiteralPath $CancelSignal -PathType Leaf)) { $stopReason='CANCELLED' }
                elseif ([DateTime]::UtcNow -ge $clientDeadline) { $stopReason='TIMEOUT' }
                if ($stopReason) {
                    # Let the client forward cancellation and release its IPC lock before terminating it.
                    [IO.File]::WriteAllText($stopPath, 'cancel')
                    if (-not $process.WaitForExit(5000)) {
                        try { $process.Kill($true); [void]$process.WaitForExit(2000) } catch {}
                    }
                    return [pscustomobject]@{ status=$stopReason; response=$null; error='client cancellation requested at the bounded deadline'; attempt=$attempt }
                }
            }
            $outText = $stdout.GetAwaiter().GetResult(); $errText = $stderr.GetAwaiter().GetResult()
            if (Test-Path -LiteralPath $responsePath -PathType Leaf) {
                try { $response = Get-Content -LiteralPath $responsePath -Raw -Encoding UTF8 | ConvertFrom-Json -AsHashtable }
                catch { $response = $null }
            } else { $response = $null }
            if ($null -eq $response) {
                if ($CancelSignal -and (Test-Path -LiteralPath $CancelSignal -PathType Leaf)) {
                    return [pscustomobject]@{ status='CANCELLED'; response=$null; error='sequence cancellation requested'; attempt=$attempt }
                }
                if ($attempt -lt $attemptLimit) { Start-Sleep -Milliseconds 150; continue }
                return [pscustomobject]@{ status='ERROR'; response=$null; error=$(if ($errText) {$errText.Trim()} else {$outText.Trim()}); attempt=$attempt }
            }
            return [pscustomobject]@{ status='RESPONSE'; response=$response; error=$null; attempt=$attempt; exit_code=$process.ExitCode }
        } finally { $process.Dispose() }
    }
}

function Test-WorldGuard([string]$TempRoot, [string]$PowerShellPath, [DateTime]$Deadline) {
    if (-not $script:GuardEnabled) { return @{ ok=$true } }
    $probe = @{ id='world_guard'; command='game_state'; timeout_seconds=8 }
    $result = Invoke-SequenceStep $probe @{} $TempRoot $PowerShellPath $script:CancelFile $Deadline
    if ($result.status -eq 'CANCELLED') { return @{ ok=$false; cancelled=$true; reason='Sequence cancellation requested.' } }
    if ($result.status -ne 'RESPONSE' -or -not $result.response.ok) { return @{ ok=$false; reason='World guard lost IPC.' } }
    $state = $result.response
    if (-not $state.game_running -or -not $state.world_ready -or -not $state.player_ready -or
        $state.player_dead -or $state.player_unconscious -or $state.save_load_active -or $state.world_transition_active -or
        [string]::IsNullOrWhiteSpace([string]$state.world_name)) {
        return @{ ok=$false; reason='World guard stopped on death, loading, transition or unavailable player.' }
    }
    if ($null -eq $script:GuardWorld) { $script:GuardWorld = [string]$state.world_name }
    if ($script:GuardWorld -ne [string]$state.world_name) { return @{ ok=$false; reason='World changed during the sequence.' } }
    # VOb handles carry the registry generation. A save can reload the same world name.
    $identity = Invoke-SequenceStep @{ id='world_identity'; command='player_state'; timeout_seconds=8 } @{} $TempRoot $PowerShellPath $script:CancelFile $Deadline
    if ($identity.status -ne 'RESPONSE' -or -not $identity.response.ok -or
        [string]$identity.response.vob_id -notmatch '^w([0-9]+)-v[0-9]+$') {
        return @{ ok=$false; reason='World generation could not be verified.' }
    }
    $generation = $Matches[1]
    if ($null -eq $script:GuardGeneration) { $script:GuardGeneration = $generation }
    if ($script:GuardGeneration -ne $generation) { return @{ ok=$false; reason='World generation changed during the sequence.' } }
    return @{ ok=$true }
}

function Invoke-WaitForCondition($Wait, [hashtable]$Previous, [string]$StepId, [string]$TempRoot,
    [string]$PowerShellPath, [DateTime]$GlobalDeadline, [string]$CancelSignal) {
    $started = [DateTime]::UtcNow
    $deadline = $started.AddSeconds([int]$Wait.timeout_seconds)
    if ($deadline -gt $GlobalDeadline) { $deadline = $GlobalDeadline }
    $pollStep = [ordered]@{
        id = "$StepId.wait"
        command = [string]$Wait.command
        timeout_seconds = [int]$Wait.timeout_seconds
    }
    if ($Wait.Contains('payload')) { $pollStep.payload = Resolve-PayloadValue $Wait.payload $Previous }
    $intervalMs = if ($Wait.Contains('interval_ms')) { [int]$Wait.interval_ms } else { 250 }
    $polls = 0
    $lastResponse = $null
    $status = 'TIMEOUT'
    $reason = 'wait condition was not satisfied before its deadline'

    while ([DateTime]::UtcNow -lt $deadline -and $polls -lt 256) {
        if ($CancelSignal -and (Test-Path -LiteralPath $CancelSignal -PathType Leaf)) { $status='CANCELLED'; $reason='Sequence cancellation requested.'; break }
        $guard = Test-WorldGuard $TempRoot $PowerShellPath $deadline
        if (-not $guard.ok) { $status=if ($guard.cancelled) { 'CANCELLED' } else { 'ERROR' }; $reason=$guard.reason; break }
        $remainingSeconds = [Math]::Max(1, [Math]::Ceiling(($deadline - [DateTime]::UtcNow).TotalSeconds))
        $pollStep.timeout_seconds = [int][Math]::Min([int]$Wait.timeout_seconds, $remainingSeconds)
        $invoked = Invoke-SequenceStep $pollStep $Previous $TempRoot $PowerShellPath $CancelSignal $deadline
        $polls++
        if ($invoked.status -eq 'CANCELLED') {
            $status = 'CANCELLED'
            $reason = $invoked.error
            break
        }
        if ($invoked.status -ne 'RESPONSE') {
            $status = if ($invoked.status -eq 'TIMEOUT') { 'TIMEOUT' } else { 'ERROR' }
            $reason = $invoked.error
            break
        }
        $lastResponse = $invoked.response
        if ([string]$lastResponse.error_code -eq 'cancelled') {
            $status = 'CANCELLED'
            $reason = 'sequence cancellation requested'
            break
        }
        $terminalCombatResult = $Wait.command -eq 'combat_status' -and
            [string]$lastResponse.status -in @('completed','cancelled','timed_out','failed')
        if ($lastResponse.ok -ne $true -and -not $terminalCombatResult) {
            $errorCode = [string]$lastResponse.error_code
            $status = if ($errorCode -in $script:UnavailableErrors) { 'UNAVAILABLE' } else { 'FAIL' }
            $reason = if ($errorCode) { "wait command failed: $errorCode" } else { "wait command failed: $($lastResponse.reason)" }
            break
        }
        $matched = $true
        foreach ($assertion in $Wait.assertions) {
            if (-not (Test-Assertion $lastResponse $assertion "$StepId.wait" $Previous)) { $matched = $false; break }
        }
        if ($matched) {
            $status = 'PASS'
            $reason = $null
            break
        }
        if ($terminalCombatResult) {
            $status = 'FAIL'
            $reason = "combat controller ended with status '$($lastResponse.status)' and reason '$($lastResponse.reason)'"
            break
        }
        $remainingMs = [int][Math]::Max(0, ($deadline - [DateTime]::UtcNow).TotalMilliseconds)
        if ($remainingMs -gt 0) { Start-Sleep -Milliseconds ([Math]::Min($intervalMs, $remainingMs)) }
    }
    return [pscustomobject]@{
        command = [string]$Wait.command
        status = $status
        reason = $reason
        polls = $polls
        duration_ms = [int]([DateTime]::UtcNow - $started).TotalMilliseconds
        response = $lastResponse
    }
}

$script:StatusRank = @{ PASS=0; UNAVAILABLE=1; SKIPPED=1; RESUMED=0; AMBIGUOUS=6; FAIL=3; ERROR=3; TIMEOUT=4; CANCELLED=5 }

function Get-FailureKind([string]$Status, [string]$Reason, $Invoked, $WaitReport) {
    if ($Status -in @('PASS','SKIPPED','RESUMED')) { return 'none' }
    if ($Status -eq 'UNAVAILABLE') { return 'unavailable' }
    if ($Status -eq 'CANCELLED') { return 'cancelled' }
    if ($Status -in @('AMBIGUOUS','ERROR')) { return 'transport' }
    if ($Status -eq 'TIMEOUT') {
        if ($WaitReport -and $WaitReport.status -eq 'TIMEOUT' -and $Reason -like 'wait condition*') { return 'mechanic' }
        if ($Invoked -and $Invoked.status -eq 'TIMEOUT') { return 'transport' }
        return 'timeout'
    }
    if ($Reason -like 'plugin rejected*' -or $Reason -like 'wait command failed*') { return 'plugin' }
    if ($Reason -like 'assertion failed*' -or $Reason -like 'expected error*' -or $Reason -like 'combat controller ended*') { return 'mechanic' }
    return 'client'
}

function Write-SequenceCheckpoint([string]$Path, $Document) {
    $full = [IO.Path]::GetFullPath($Path)
    $parent = Split-Path -Parent $full
    if ($parent -and -not (Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
    $temp = $full + '.' + [Guid]::NewGuid().ToString('N') + '.tmp'
    try {
        $bytes = [Text.UTF8Encoding]::new($false).GetBytes((ConvertTo-Json -InputObject $Document -Depth 30))
        $stream = [IO.File]::Open($temp, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
        try { $stream.Write($bytes, 0, $bytes.Length) } finally { $stream.Dispose() }
        [IO.File]::Move($temp, $full, $true)
    } finally { if ([IO.File]::Exists($temp)) { [IO.File]::Delete($temp) } }
}

function Write-NewReport([string]$Path, [string]$Text) {
    $full = [IO.Path]::GetFullPath($Path)
    $parent = Split-Path -Parent $full
    if ($parent) { [void][IO.Directory]::CreateDirectory($parent) }
    $bytes = [Text.UTF8Encoding]::new($false).GetBytes($Text)
    $stream = [IO.File]::Open($full, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
    try { $stream.Write($bytes, 0, $bytes.Length) } finally { $stream.Dispose() }
}

function Get-CheckpointState([string]$TempRoot, [string]$PowerShellPath, [DateTime]$Deadline) {
    function Read-Probe([string]$Command, $Payload) {
        $probe = @{ id=('checkpoint_' + $Command); command=$Command; timeout_seconds=8; payload=$Payload }
        $answer = Invoke-SequenceStep $probe @{} $TempRoot $PowerShellPath $script:CancelFile $Deadline
        if ($answer.status -ne 'RESPONSE' -or -not $answer.response.ok) { throw "Cannot verify checkpoint state through $Command." }
        return $answer.response
    }
    $game = Read-Probe 'game_state' @{}
    if (-not $game.game_running -or -not $game.world_ready -or -not $game.player_ready -or
        $game.active_menu -or $game.player_dead -or $game.player_unconscious -or $game.save_load_active -or
        $game.world_transition_active -or [string]::IsNullOrWhiteSpace([string]$game.world_name)) {
        throw 'Checkpoint requires a ready, controllable world.'
    }
    $player = Read-Probe 'player_state' @{}
    if ([string]$player.vob_id -notmatch '^w([0-9]+)-v[0-9]+$' -or -not $player.progression) {
        throw 'Checkpoint requires player progression and world generation.'
    }
    $generation = $Matches[1]
    $items = @(); $offset = 0
    do {
        $page = Read-Probe 'inventory_list' @{ offset=$offset; limit=100 }
        if (-not $page.available -or $page.total -gt 4096 -or ($offset -lt $page.total -and @($page.items).Count -eq 0)) {
            throw 'Checkpoint inventory is unavailable or incomplete.'
        }
        $items += @($page.items | ForEach-Object { [ordered]@{ instance=$_.instance; amount=$_.amount } })
        $offset += @($page.items).Count
    } while ($offset -lt $page.total)
    $state = [ordered]@{ world=[string]$game.world_name; generation=$generation; progression=$player.progression
        items=@($items | Sort-Object { $_.instance }, { $_.amount }) }
    return @{ state=$state; sha256=Get-DevBridgeObjectHash $state }
}

function Save-CheckpointDocument([string]$Path, $Document) {
    $Document['checksum'] = $null
    $Document['checksum'] = Get-DevBridgeObjectHash $Document
    Write-SequenceCheckpoint $Path $Document
}

function Invoke-StepList($Steps, [hashtable]$Previous, $Results, [hashtable]$State, [string]$TempRoot, [string]$PowerShellPath,
    [DateTime]$GlobalDeadline, [hashtable]$Restored, [scriptblock]$AfterStep, [scriptblock]$BeforeStep = $null) {
    foreach ($step in $Steps) {
        if ($Restored -and $Restored.ContainsKey([string]$step.id)) {
            $entry = $Restored[[string]$step.id]
            $Previous[[string]$step.id] = $entry.response
            $Results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='RESUMED'; failure_kind='none'; reason='restored from checkpoint'; duration_ms=0; response=$entry.response })
            continue
        }
        if ($State.skip) {
            $Results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='SKIPPED'; failure_kind='none'; reason='a prior step failed'; duration_ms=0 })
            continue
        }
        if ($script:CancelFile -and (Test-Path -LiteralPath $script:CancelFile -PathType Leaf)) {
            $Results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='CANCELLED'; failure_kind='cancelled'; reason='sequence cancellation requested before this step'; duration_ms=0 })
            $State.overall='CANCELLED'; $State.skip=$true; continue
        }
        if ([DateTime]::UtcNow -ge $GlobalDeadline) {
            $Results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='TIMEOUT'; failure_kind='timeout'; reason='sequence deadline expired'; duration_ms=0 })
            $State.overall='TIMEOUT'; $State.skip=$true; continue
        }
        $guard = Test-WorldGuard $TempRoot $PowerShellPath $GlobalDeadline
        if (-not $guard.ok) {
            $guardStatus=if ($guard.cancelled) { 'CANCELLED' } else { 'ERROR' }
            $guardKind=if ($guard.cancelled) { 'cancelled' } else { 'precondition' }
            $Results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status=$guardStatus; failure_kind=$guardKind; reason=$guard.reason; duration_ms=0 })
            $State.overall=$guardStatus; $State.skip=$true; $State['guard_failed']=$true; continue
        }
        if ($step.Contains('run_if')) {
            $condition=Test-RunCondition $step.run_if $Previous
            if ($null -eq $condition -or -not $condition) {
                $reason=if ($null -eq $condition) { 'run_if source was unavailable' } else { 'run_if condition was false' }
                $Results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='SKIPPED'; failure_kind='none'; reason=$reason; duration_ms=0 })
                # Skipped branches do not establish that the requested behavior was observed.
                if ($State.overall -eq 'PASS') { $State.overall='UNAVAILABLE' }
                continue
            }
        }
        if ($BeforeStep) { & $BeforeStep $step }
        $stepStarted=[DateTime]::UtcNow
        $invoked=Invoke-SequenceStep $step $Previous $TempRoot $PowerShellPath $script:CancelFile $GlobalDeadline
        $status=$invoked.status; $reason=$invoked.error; $response=$invoked.response
        $waitReport = $null
        $assertionResults = [Collections.Generic.List[object]]::new()
        $mutating = Test-StepMutates $step
        if ($status -eq 'CANCELLED' -and $mutating) {
            $status='AMBIGUOUS'; $reason='mutating request cancelled without a trustworthy response'
        } elseif ($status -eq 'CANCELLED') {
            $reason = 'sequence cancellation requested'
        } elseif ($status -in @('TIMEOUT','ERROR') -and $mutating) {
            # A state-changing request without a trustworthy answer may or may not have been applied.
            $status = 'AMBIGUOUS'
            $reason = "outcome of mutating command '$($step.command)' is unknown: $reason"
        } elseif ($status -eq 'RESPONSE') {
            $errorCode=[string]$response.error_code
            if ($errorCode -eq 'cancelled') {
                if ($mutating) { $status='AMBIGUOUS'; $reason='Mutating request cancelled; verify its outcome before retrying.' }
                else { $status='CANCELLED'; $reason='sequence cancellation requested' }
            } elseif ($response.ok -eq $true) {
                if ($step.Contains('expect_error_code')) { $status='FAIL'; $reason="expected error '$($step.expect_error_code)', received success" }
                else { $status='PASS' }
            } elseif ($step.Contains('expect_error_code') -and $errorCode -ceq [string]$step.expect_error_code) {
                $status='PASS'; $reason="expected error $errorCode"
            } elseif ($step.Contains('expect_error_code')) {
                $status='FAIL'; $reason="expected error '$($step.expect_error_code)', received '$errorCode'"
            } elseif ($errorCode -in $script:UnavailableErrors) {
                $status='UNAVAILABLE'; $reason="command unavailable: $errorCode"
            } else {
                $status='FAIL'; $reason="plugin rejected request: $errorCode"
            }
            $Previous[[string]$step.id]=$response
            if ($status -eq 'PASS' -and $step.Contains('assertions')) {
                foreach ($assertion in $step.assertions) {
                    $matched = Test-Assertion $response $assertion ([string]$step.id) $Previous
                    $assertionResults.Add([ordered]@{ definition=$assertion; passed=[bool]$matched })
                    if (-not $matched) {
                        $status='FAIL'; $reason="assertion failed at '$($assertion.path)'"; break
                    }
                }
            }
            if ($status -eq 'PASS' -and $step.Contains('wait_for')) {
                $waitReport = Invoke-WaitForCondition $step.wait_for $Previous ([string]$step.id) $TempRoot $PowerShellPath $GlobalDeadline $script:CancelFile
                if ($waitReport.status -ne 'PASS') {
                    $status = $waitReport.status
                    $reason = $waitReport.reason
                    if ($reason -like '*World*' -or $reason -like '*world*') { $State['guard_failed']=$true }
                } else {
                    $response['wait_response'] = $waitReport.response
                    $response['wait_polls'] = $waitReport.polls
                    $response['wait_elapsed_ms'] = $waitReport.duration_ms
                    $Previous[[string]$step.id] = $response
                }
            }
        }
        # An accepted mutation with an unmet effect check has an uncertain outcome.
        # Never continue or retry it, even when continue_on_failure is set.
        if ($mutating -and $invoked.status -eq 'RESPONSE' -and $response.ok -eq $true -and $status -ne 'PASS') {
            $reason = "Outcome of accepted mutating command '$($step.command)' needs verification: $reason"
            $status = 'AMBIGUOUS'
        }
        $kind = Get-FailureKind $status ([string]$reason) $invoked $waitReport
        $Results.Add([pscustomobject]@{ id=$step.id; command=$step.command; phase=$step.phase; artificial_setup=([string]$step.command -eq 'test_setup'); status=$status; failure_kind=$kind; reason=$reason; attempt=$invoked.attempt; duration_ms=[int]([DateTime]::UtcNow-$stepStarted).TotalMilliseconds; response=$response; assertions=$assertionResults.ToArray(); wait_for=$waitReport })
        if ($AfterStep) { & $AfterStep $step $status $response }
        if ($script:StopAfterStep -and $step.id -eq $script:StopAfterStep -and $status -eq 'PASS') {
            $State.overall='CANCELLED'; $State.skip=$true; continue
        }
        if ($status -eq 'CANCELLED') { $State.overall='CANCELLED'; $State.skip=$true; continue }
        if ($status -eq 'AMBIGUOUS') {
            $State.overall='AMBIGUOUS'
            $State.skip=$true; continue
        }
        if ($status -notin @('PASS') ) {
            $State.overall = if ($status -eq 'TIMEOUT') { 'TIMEOUT' } elseif ($status -eq 'ERROR') { 'ERROR' } elseif ($status -eq 'UNAVAILABLE' -and $State.overall -eq 'PASS') { 'UNAVAILABLE' } elseif ($status -eq 'UNAVAILABLE') { $State.overall } else { 'FAIL' }
            $continueOnFailure = $false
            if ($step.Contains('continue_on_failure')) { $continueOnFailure = [bool]$step['continue_on_failure'] }
            if (-not $continueOnFailure -or $status -in @('ERROR','TIMEOUT')) { $State.skip=$true }
        }
    }
}

function New-SequenceSummary($Report) {
    $lines = [Collections.Generic.List[string]]::new()
    $lines.Add("# Sequence report: $($Report.sequence)")
    $lines.Add('')
    $lines.Add("- Status: **$($Report.status)**")
    $lines.Add("- Duration: $($Report.duration_ms) ms")
    if ($Report.Contains('iterations_run')) { $lines.Add("- Iterations: $($Report.iterations_run) (pass rate $($Report.aggregate.pass_rate))") }
    if ($Report.failure_kinds.Count -gt 0) {
        $lines.Add("- Failure kinds: " + (($Report.failure_kinds.GetEnumerator() | Sort-Object Name | ForEach-Object { "$($_.Name)=$($_.Value)" }) -join ', '))
    }
    $lines.Add('')
    $lines.Add('| Step | Command | Status | Kind | Reason |')
    $lines.Add('|------|---------|--------|------|--------|')
    foreach ($step in $Report.steps) {
        $reasonText = ([string]$step.reason) -replace '[\r\n|]', ' '
        $lines.Add("| $($step.id) | $($step.command) | $($step.status) | $($step.failure_kind) | $reasonText |")
    }
    if ($Report.Contains('cleanup') -and $Report.cleanup.Count -gt 0) {
        $lines.Add(''); $lines.Add('## Cleanup'); $lines.Add('')
        foreach ($step in $Report.cleanup) { $lines.Add("- $($step.id): $($step.status)") }
    }
    if ($Report.Contains('aggregate') -and $Report.aggregate.flaky_steps.Count -gt 0) {
        $lines.Add(''); $lines.Add("Flaky steps: " + ($Report.aggregate.flaky_steps -join ', '))
    }
    return ($lines -join "`n") + "`n"
}

try {
    $overrides = $null
    if ($ParametersJson) {
        if ($ParametersJson.Length -gt 4096) { throw '-ParametersJson is too long.' }
        try { $overrides = $ParametersJson | ConvertFrom-Json -AsHashtable } catch { throw '-ParametersJson is not valid JSON.' }
        if ($overrides -isnot [System.Collections.IDictionary]) { throw '-ParametersJson must be a JSON object.' }
    }
    $validated = Read-Sequence $SequencePath $overrides
    $sequence = $validated.Sequence
    $script:ClientScript = [IO.Path]::GetFullPath($ClientScript)
    if (-not (Test-Path -LiteralPath $script:ClientScript -PathType Leaf)) { throw "Bundled client script not found: $script:ClientScript" }
    if ($GameRoot -and $ExchangeDirectory) { throw 'Specify either -GameRoot or -ExchangeDirectory, not both.' }
    if ($GameRoot) { $script:GameRoot = [IO.Path]::GetFullPath($GameRoot) }
    if ($ExchangeDirectory) { $script:ExchangeDirectory = [IO.Path]::GetFullPath($ExchangeDirectory) }
    if ($CancelFile) { $script:CancelFile = [IO.Path]::GetFullPath($CancelFile) }
    if ($Resume -and -not $CheckpointPath) { throw '-Resume requires -CheckpointPath.' }
    if ($StopAfterStep -and (-not $CheckpointPath -or $validated.ContainsMutations -or
        $StopAfterStep -notin @($sequence.steps | ForEach-Object { $_.id }))) {
        throw '-StopAfterStep requires a checkpoint and a read-only sequence with that step.'
    }
    $script:StopAfterStep = $StopAfterStep
    if ($CheckpointPath -and @($validated.CleanupSteps | Where-Object { Test-StepMutates $_ }).Count) {
        throw 'Checkpointing with mutating cleanup is not supported; restore the baseline instead.'
    }
    if ($CheckpointPath -and $validated.RepeatCount -gt 1) { throw 'Checkpoints are supported only for sequences without repeat.' }
    if ($validated.ContainsMutations -and -not $ValidateOnly -and -not $AllowMutations) {
        throw 'This sequence mutates game state. Review its steps and rerun with -AllowMutations only in a dedicated test world.'
    }
    if ($ValidateOnly) {
        [pscustomobject]@{ valid=$true; name=$sequence.name; sequence_version=$sequence.sequence_version; steps=$sequence.steps.Count; cleanup_steps=@($validated.CleanupSteps).Count; repeat=$validated.RepeatCount; contains_mutations=$validated.ContainsMutations; max_duration_seconds=$sequence.max_duration_seconds; initial_save_slot=$sequence.initial_save_slot } | ConvertTo-Json -Compress
        exit 0
    }
    $outputPaths = @($ResultPath, $SummaryPath, $CheckpointPath | Where-Object { $_ } | ForEach-Object { [IO.Path]::GetFullPath($_) })
    if (@($outputPaths | Sort-Object -Unique).Count -ne $outputPaths.Count) { throw 'Output paths must be distinct.' }
    foreach ($path in $outputPaths) {
        if ($path -eq $validated.Path -or $path -eq $script:ClientScript) { throw 'Output must not replace an input script or sequence.' }
        if ($GameRoot) {
            $saves = [IO.Path]::GetFullPath((Join-Path $GameRoot 'saves')) + [IO.Path]::DirectorySeparatorChar
            if ($path.StartsWith($saves, [StringComparison]::OrdinalIgnoreCase)) { throw 'Output must not be written into game saves.' }
        }
        if ((Test-Path -LiteralPath $path) -and -not ($Resume -and $CheckpointPath -and $path -eq [IO.Path]::GetFullPath($CheckpointPath))) {
            throw "Output already exists: $path"
        }
    }
    if ($sequence.Contains('initial_save_slot') -and -not $BaselineRestored) { throw 'Load the declared baseline first, then specify -BaselineRestored, or run through a confirmed suite.' }

    $restored = @{}
    $checkpointDocument = $null
    if ($Resume) {
        $checkpointFull = [IO.Path]::GetFullPath($CheckpointPath)
        if (-not (Test-Path -LiteralPath $checkpointFull -PathType Leaf)) { throw "Checkpoint not found: $checkpointFull" }
        try { $checkpointDocument = Read-DevBridgeArtifact $checkpointFull }
        catch { throw 'Checkpoint is not valid JSON.' }
        if ($checkpointDocument.checkpoint_version -ne 2 -or $checkpointDocument.steps -isnot [array]) { throw 'Checkpoint format is not supported; restore the baseline and start again.' }
        $checksum = $checkpointDocument.checksum
        $checkpointDocument['checksum'] = $null
        if (-not $checksum -or (Get-DevBridgeObjectHash $checkpointDocument) -cne $checksum) { throw 'Checkpoint checksum mismatch.' }
        if ((Get-DevBridgeObjectHash $checkpointDocument.parameters) -cne (Get-DevBridgeObjectHash $validated.Parameters)) { throw 'Checkpoint parameters differ; refusing to resume.' }
        if ([string]$checkpointDocument.sequence_sha256 -ne $validated.Sha256) { throw 'Checkpoint belongs to a different version of this sequence file (SHA-256 mismatch); refusing to resume.' }
        if ($checkpointDocument.pending -or $checkpointDocument.mutation_started -or -not $checkpointDocument.snapshot) {
            throw 'An operation may have been executed; cannot be resumed automatically. Restore the baseline first.'
        }
        $position = 0
        foreach ($entry in $checkpointDocument.steps) {
            if ($position -ge $sequence.steps.Count -or [string]$entry.id -ne [string]$sequence.steps[$position].id) { throw 'Checkpoint step order does not match the sequence.' }
            $definition = $sequence.steps[$position]
            if ([string]$entry.status -ne 'PASS' -or (Test-StepMutates $definition)) {
                throw 'Checkpoint contains an unsafe step; restore the baseline first.'
            }
            $restored[[string]$entry.id] = $entry
            $position++
        }
    }

    $powerShell = (Get-Command pwsh -ErrorAction Stop).Source
    $tempRoot = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-sequence-" + [Guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($tempRoot)
    $started = [DateTime]::UtcNow
    $globalDeadline = $started.AddSeconds([int]$sequence.max_duration_seconds)
    $script:GuardEnabled = $validated.ContainsMutations -and [bool]($script:GameRoot -or $script:ExchangeDirectory)
    $script:GuardWorld = $null
    $script:GuardGeneration = $null
    $iterations = [Collections.Generic.List[object]]::new()
    $lastResults = $null; $lastCleanup = $null
    $checkpointSteps = [Collections.Generic.List[object]]::new()
    foreach ($step in $sequence.steps) { if ($restored.ContainsKey([string]$step.id)) { $checkpointSteps.Add($restored[[string]$step.id]) } }
    $afterStep = $null; $beforeStep = $null
    if ($CheckpointPath) {
        $snapshot = Get-CheckpointState $tempRoot $powerShell $globalDeadline
        if ($Resume -and $snapshot.sha256 -cne $checkpointDocument.snapshot.sha256) {
            throw 'Current world or player state differs from the checkpoint; restore the baseline first.'
        }
        if ($Resume) {
            # Re-read completed steps and validate their assertions before using their responses.
            $validatedPrevious = @{}
            foreach ($definition in $sequence.steps) {
                if (-not $restored.ContainsKey([string]$definition.id)) { break }
                if ($definition.Contains('wait_for') -or
                    ($definition.Contains('run_if') -and -not (Test-RunCondition $definition.run_if $validatedPrevious))) {
                    throw "Completed step '$($definition.id)' cannot be safely revalidated."
                }
                $observed = Invoke-SequenceStep $definition $validatedPrevious $tempRoot $powerShell $script:CancelFile $globalDeadline
                if ($observed.status -ne 'RESPONSE' -or
                    (-not $observed.response.ok -and (-not $definition.Contains('expect_error_code') -or
                    $observed.response.error_code -cne $definition.expect_error_code))) {
                    throw "Completed observation '$($definition.id)' changed; restore the baseline and start again."
                }
                $validatedPrevious[[string]$definition.id] = $observed.response
                foreach ($assertion in @($definition.assertions)) {
                    if ($null -ne $assertion -and -not (Test-Assertion $observed.response $assertion ([string]$definition.id) $validatedPrevious)) {
                        throw "Completed assertion '$($definition.id)' changed; restore the baseline and start again."
                    }
                }
                $restored[[string]$definition.id].response = $observed.response
            }
        }
        $checkpointState = [ordered]@{
            checkpoint_version=2; sequence=$sequence.name; sequence_version=$sequence.sequence_version
            sequence_sha256=$validated.Sha256; parameters=$validated.Parameters
            initial_save_slot=$sequence.initial_save_slot; required_world=$sequence.required_world
            snapshot=$snapshot; steps=$checkpointSteps; pending=$null; mutation_started=$false
            interruption_reason=$null; updated_utc=[DateTime]::UtcNow.ToString('o'); checksum=$null
        }
        $beforeStep = {
            param($step)
            $checkpointState.pending = @{ id=[string]$step.id; command=[string]$step.command; mutating=[bool](Test-StepMutates $step) }
            if (Test-StepMutates $step) { $checkpointState.mutation_started = $true }
            $checkpointState.interruption_reason = 'operation in flight'
            $checkpointState.updated_utc = [DateTime]::UtcNow.ToString('o')
            Save-CheckpointDocument $CheckpointPath $checkpointState
        }
        $afterStep = {
            param($step, $status, $response)
            if ($status -eq 'PASS') {
                $checkpointSteps.Add([ordered]@{ id=[string]$step.id; command=[string]$step.command; status=[string]$status; response=$response })
                if (-not $checkpointState.mutation_started) { $checkpointState.snapshot = Get-CheckpointState $tempRoot $powerShell $globalDeadline }
            }
            $checkpointState.steps = $checkpointSteps.ToArray()
            $checkpointState.pending = $null
            $checkpointState.interruption_reason = if ($status -ne 'PASS') { [string]$status } elseif ($step.id -eq $script:StopAfterStep) { 'controlled stop' } else { $null }
            $checkpointState.updated_utc = [DateTime]::UtcNow.ToString('o')
            Save-CheckpointDocument $CheckpointPath $checkpointState
        }
        $checkpointState.steps = $checkpointSteps.ToArray()
        if (-not $Resume) { Save-CheckpointDocument $CheckpointPath $checkpointState }
    }
    try {
        for ($iteration = 1; $iteration -le $validated.RepeatCount; $iteration++) {
            $iterationStarted = [DateTime]::UtcNow
            $previous = @{}
            $results = [Collections.Generic.List[object]]::new()
            $state = @{ overall='PASS'; skip=$false }
            $cleanupResults = [Collections.Generic.List[object]]::new()
            $preflightPassed = $true
            try {
                if ($sequence.Contains('required_world')) {
                    $worldCheck = @{ id='required_world'; phase='precheck'; command='game_state'; timeout_seconds=8
                        assertions=@(@{path='world_name';equals=$sequence.required_world}) }
                    Invoke-StepList @($worldCheck) $previous $results $state $tempRoot $powerShell $globalDeadline $null $null
                    $preflightPassed = -not $state.skip
                    if (-not $preflightPassed) {
                        $state.overall = 'ERROR'
                        $results[0].failure_kind = 'precondition'
                        $results[0].reason = 'Required world is unavailable or does not match.'
                    }
                }
                Invoke-StepList $sequence.steps $previous $results $state $tempRoot $powerShell $globalDeadline $(if ($iteration -eq 1) { $restored } else { $null }) $afterStep $beforeStep
            } catch {
                $state.overall = 'ERROR'
                $state.skip = $true
                $results.Add([pscustomobject]@{ id='runner_error'; command=''; status='ERROR'; failure_kind='client'; reason=$_.Exception.Message; duration_ms=0 })
            } finally { if ($preflightPassed -and @($validated.CleanupSteps).Count -gt 0) {
                $cleanupState = @{ overall='PASS'; skip=$false }
                $savedCancelFile = $script:CancelFile
                $savedGuard = $script:GuardEnabled
                try {
                    $script:CancelFile = $null
                    $cleanupDeadline = [DateTime]::UtcNow.AddSeconds(120)
                    foreach ($cleanup in @($validated.CleanupSteps)) {
                        $releaseOnly = -not (Test-StepMutates $cleanup) -or
                            $cleanup.command -in @('combat_cancel','events_stop','camera_restore') -or
                            ($cleanup.command -in @('monitor','script_trace') -and $cleanup.payload.action -eq 'stop')
                        $guardedRestore = $savedGuard -and $state.overall -eq 'FAIL' -and
                            $cleanup.command -eq 'test_setup' -and $cleanup.payload.action -eq 'restore'
                        if (-not $releaseOnly -and (-not $guardedRestore -and $state.overall -ne 'PASS' -or $state.guard_failed -or $cleanupState.guard_failed)) {
                            $cleanupResults.Add([pscustomobject]@{ id=$cleanup.id; command=$cleanup.command; status='SKIPPED'; failure_kind='precondition'; reason='State is uncertain; restore the baseline before further mutations.'; duration_ms=0 })
                            continue
                        }
                        # Release operations use their own engine-side guards. Other cleanup
                        # operations must recheck the world before execution.
                        $script:GuardEnabled = if ($releaseOnly) { $false } else { $savedGuard }
                        Invoke-StepList @($cleanup) $previous $cleanupResults $cleanupState $tempRoot $powerShell $cleanupDeadline $null $null
                    }
                } finally { $script:CancelFile = $savedCancelFile; $script:GuardEnabled = $savedGuard }
                if ($cleanupState.overall -ne 'PASS' -and $state.overall -eq 'PASS') { $state.overall = 'FAIL' }
            } }
            $iterations.Add([pscustomobject]@{ iteration=$iteration; status=$state.overall; duration_ms=[int]([DateTime]::UtcNow-$iterationStarted).TotalMilliseconds; steps=$results.ToArray(); cleanup=$cleanupResults.ToArray() })
            $lastResults = $results; $lastCleanup = $cleanupResults
            if ($state.overall -in @('CANCELLED','TIMEOUT')) { break }
            if ($validated.RepeatStopOnFailure -and $state.overall -notin @('PASS','UNAVAILABLE')) { break }
        }
    } finally {
        $resolvedTemp=[IO.Path]::GetFullPath($tempRoot); $tempParent=[IO.Path]::GetFullPath([IO.Path]::GetTempPath())
        if ($resolvedTemp.StartsWith($tempParent,[StringComparison]::OrdinalIgnoreCase) -and
            (Split-Path -Parent $resolvedTemp) -eq $tempParent.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
            Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
        } else { throw 'Refusing to remove sequence temp data outside the system temp directory.' }
    }

    $overall = 'PASS'
    foreach ($item in $iterations) { if ($script:StatusRank[[string]$item.status] -gt $script:StatusRank[$overall]) { $overall = [string]$item.status } }
    $failureKinds = @{}
    foreach ($item in $iterations) { foreach ($step in $item.steps) { if ($step.failure_kind -ne 'none') { $failureKinds[[string]$step.failure_kind] = 1 + [int]$failureKinds[[string]$step.failure_kind] } } }
    $report=[ordered]@{ report_version=2; sequence=$sequence.name; sequence_version=[int]$sequence.sequence_version; sequence_sha256=$validated.Sha256; parameters=$validated.Parameters; status=$overall; started_utc=$started.ToString('o'); duration_ms=[int]([DateTime]::UtcNow-$started).TotalMilliseconds
        failure_kinds=$failureKinds; steps=$lastResults.ToArray() }
    $versionStep = $lastResults | Where-Object { $_.response.plugin_version } | Select-Object -First 1
    $dllPath = if ($script:GameRoot) { Join-Path $script:GameRoot 'System/Autorun/ZenGinDevBridge.dll' } else { $null }
    $report['environment'] = [ordered]@{
        plugin_version = $versionStep.response.plugin_version
        protocol_version = $versionStep.response.protocol_version
        dll_sha256 = if ($dllPath -and (Test-Path -LiteralPath $dllPath -PathType Leaf)) { (Get-FileHash -LiteralPath $dllPath -Algorithm SHA256).Hash } else { $null }
    }
    $report['evidence'] = [ordered]@{
        preconditions = @($lastResults | Where-Object phase -eq 'precheck' | ForEach-Object { $_.id })
        artificial_setup = @($lastResults | Where-Object artificial_setup | ForEach-Object { $_.id })
        actions = @($lastResults | Where-Object phase -eq 'action' | ForEach-Object { $_.id })
        verification = @($lastResults | Where-Object phase -eq 'verify' | ForEach-Object { $_.id })
        incomplete = (@($lastResults | Where-Object { $_.status -notin @('PASS','RESUMED') }).Count -gt 0)
    }
    if ($validated.Parameters.Count -gt 0) { $report['parameters']=$validated.Parameters }
    if (@($validated.CleanupSteps).Count -gt 0) { $report['cleanup']=$lastCleanup.ToArray() }
    if ($Resume) { $report['resumed_steps']=@($restored.psbase.Keys | Sort-Object) }
    if ($validated.RepeatCount -gt 1 -or $iterations.Count -gt 1) {
        $perStep = [ordered]@{}
        foreach ($item in $iterations) {
            foreach ($step in $item.steps) {
                $key = [string]$step.id
                if (-not $perStep.Contains($key)) { $perStep[$key] = [ordered]@{ statuses=[ordered]@{}; durations=[Collections.Generic.List[int]]::new() } }
                $perStep[$key].statuses[[string]$step.status] = 1 + [int]$perStep[$key].statuses[[string]$step.status]
                $perStep[$key].durations.Add([int]$step.duration_ms)
            }
        }
        $stepStats = [ordered]@{}; $flaky = @()
        foreach ($key in $perStep.psbase.Keys) {
            $durations = $perStep[$key].durations
            $measure = $durations | Measure-Object -Minimum -Maximum -Average
            $stepStats[$key] = [ordered]@{ statuses=$perStep[$key].statuses; duration_ms_min=[int]$measure.Minimum; duration_ms_max=[int]$measure.Maximum; duration_ms_mean=[Math]::Round([double]$measure.Average, 1); duration_stats=Get-DevBridgeDurationStats $durations }
            if ($perStep[$key].statuses.Count -gt 1) { $flaky += $key }
        }
        $passed = @($iterations | Where-Object { $_.status -eq 'PASS' }).Count
        $report['iterations_run'] = $iterations.Count
        $report['iterations'] = $iterations.ToArray()
        $report['aggregate'] = [ordered]@{ requested=$validated.RepeatCount; completed=$iterations.Count; passed=$passed; pass_rate=[Math]::Round($passed / [double]$iterations.Count, 3); per_step=$stepStats; flaky_steps=$flaky; runs=Get-DevBridgeRunStats $iterations.ToArray() }
    }
    $reportJson=ConvertTo-Json -InputObject $report -Depth 30
    if ($ResultPath) {
        $resultFull=[IO.Path]::GetFullPath($ResultPath); $parent=Split-Path -Parent $resultFull
        if ($parent -and -not(Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
        Write-NewReport $resultFull $reportJson
    }
    if ($SummaryPath) {
        $summaryFull=[IO.Path]::GetFullPath($SummaryPath); $parent=Split-Path -Parent $summaryFull
        if ($parent -and -not(Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
        Write-NewReport $summaryFull (New-SequenceSummary $report)
    }
    $steps = $report.steps
    [pscustomobject]@{ sequence=$report.sequence; status=$overall; duration_ms=$report.duration_ms
        passed=@($steps|Where-Object status -in @('PASS','RESUMED')).Count; failed=@($steps|Where-Object status -in @('FAIL','ERROR','TIMEOUT')).Count
        cancelled=@($steps|Where-Object status -eq 'CANCELLED').Count; unavailable=@($steps|Where-Object status -eq 'UNAVAILABLE').Count
        ambiguous=@($steps|Where-Object status -eq 'AMBIGUOUS').Count; iterations=$iterations.Count } | ConvertTo-Json -Compress
    if ($overall -notin @('PASS','UNAVAILABLE')) { exit 1 }
    exit 0
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    if ($_.ScriptStackTrace) { [Console]::Error.WriteLine($_.ScriptStackTrace) }
    exit 1
}
