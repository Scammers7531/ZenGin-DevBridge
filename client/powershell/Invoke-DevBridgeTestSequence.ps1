[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$SequencePath,
    [string]$ClientScript = (Join-Path $PSScriptRoot 'Query-DevBridge.ps1'),
    [string]$GameRoot,
    [string]$ExchangeDirectory,
    [string]$ResultPath,
    [string]$CancelFile,
    [switch]$AllowMutations,
    [switch]$ValidateOnly
)

$ErrorActionPreference = 'Stop'
$script:SupportedCommands = @(
    'ping','vob','raycast','raycast_batch','surface_grid','scenario_start','scenario_status',
    'camera_get','camera_set','camera_restore','vob_search','vob_hierarchy','npc_search','npc_inspect',
    'player_state','player_collision','waypoint_search','waypoint_inspect','waynet_nearest',
    'waynet_local_graph','waynet_check','waynet_route','daedalus_search','daedalus_read','mover_inspect',
    'trigger_search','trigger_inspect','mob_inspect','lock_state','trade_state','trade_items','trade_transfer','trade_commit','trade_cancel',
    'player_teleport','player_turn','player_move','player_walk_to','screenshot','monitor','game_state',
    'menu_state','menu_list','menu_select','menu_open','menu_back','save_list','save_inspect','save_create',
    'save_load','save_status','dialogue_state','dialogue_choices','dialogue_select','dialogue_advance',
    'dialogue_history','npc_interact','vob_focus','vob_interact','item_pickup','inventory_list',
    'inventory_use','inventory_equip','inventory_unequip','item_drop','journal_read','events_start','events_read','events_stop',
    'combat_state','damage_history','weapon_draw','weapon_sheath','combat_attack','combat_block',
    'combat_dodge','combat_engage','combat_status','combat_cancel','test_setup','visual_diagnostics'
)
$script:MutatingCommands = @(
    'scenario_start','camera_set','player_teleport','player_turn','player_move','player_walk_to',
    'menu_select','menu_open','menu_back','save_create','save_load','dialogue_select','dialogue_advance','trade_transfer','trade_commit','trade_cancel',
    'npc_interact','vob_focus','vob_interact','item_pickup','inventory_use','inventory_equip','inventory_unequip','item_drop','weapon_draw',
    'weapon_sheath','combat_attack','combat_block','combat_dodge','combat_engage','combat_cancel','test_setup'
)
$script:WaitForCommands = @(
    'ping','game_state','menu_state','player_state','player_collision','npc_search','npc_inspect',
    'inventory_list','combat_state','combat_status','damage_history','events_read','dialogue_state',
    'dialogue_choices','trade_state','trade_items','mover_inspect','trigger_search','trigger_inspect','mob_inspect',
    'lock_state','save_status'
)
$script:UnavailableErrors = @('capability_disabled','game_not_running','world_unavailable','player_unavailable')

function Read-Sequence([string]$Path) {
    $resolved = [IO.Path]::GetFullPath($Path)
    if (-not (Test-Path -LiteralPath $resolved -PathType Leaf)) { throw "Sequence file not found: $resolved" }
    try { $sequence = Get-Content -LiteralPath $resolved -Raw -Encoding UTF8 | ConvertFrom-Json -AsHashtable }
    catch { throw "Sequence is not valid JSON: $($_.Exception.Message)" }
    if ($sequence -isnot [System.Collections.IDictionary]) { throw 'Sequence root must be a JSON object.' }
    $rootKeys = @('sequence_version','name','description','max_duration_seconds','requires_mutations','steps')
    foreach ($key in $sequence.Keys) { if ($key -notin $rootKeys) { throw "Unsupported sequence property: $key" } }
    if ($sequence.sequence_version -ne 1) { throw 'sequence_version must be 1.' }
    if ([string]::IsNullOrWhiteSpace([string]$sequence.name) -or $sequence.name.Length -gt 100) { throw 'name must contain 1 to 100 characters.' }
    if ($sequence.max_duration_seconds -isnot [int] -and $sequence.max_duration_seconds -isnot [long]) { throw 'max_duration_seconds must be an integer.' }
    if ($sequence.max_duration_seconds -lt 1 -or $sequence.max_duration_seconds -gt 1800) { throw 'max_duration_seconds must be between 1 and 1800.' }
    if ($sequence.requires_mutations -isnot [bool]) { throw 'requires_mutations must be a JSON boolean.' }
    if ($sequence.Contains('description') -and ([string]$sequence.description).Length -gt 500) { throw 'description must contain at most 500 characters.' }
    if ($sequence.steps -isnot [array] -or $sequence.steps.Count -lt 1 -or $sequence.steps.Count -gt 64) { throw 'steps must contain between 1 and 64 entries.' }

    $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $hasMutation = $false
    foreach ($step in $sequence.steps) {
        if ($step -isnot [System.Collections.IDictionary]) { throw 'Each step must be a JSON object.' }
        $stepKeys = @('id','command','timeout_seconds','payload','assertions','expect_error_code','retry_on_transport_error','continue_on_failure','run_if','wait_for')
        foreach ($key in $step.Keys) { if ($key -notin $stepKeys) { throw "Unsupported property '$key' in step '$($step.id)'." } }
        if ([string]$step.id -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,47}$') { throw 'Every step needs a valid id (1 to 48 safe characters).' }
        $priorIds = @($seen)
        if (-not $seen.Add([string]$step.id)) { throw "Duplicate step id: $($step.id)" }
        if ([string]$step.command -notin $script:SupportedCommands) { throw "Unsupported command in step '$($step.id)': $($step.command)" }
        if ($step.timeout_seconds -isnot [int] -and $step.timeout_seconds -isnot [long]) { throw "timeout_seconds for '$($step.id)' must be an integer." }
        if ($step.timeout_seconds -lt 1 -or $step.timeout_seconds -gt 120) { throw "timeout_seconds for '$($step.id)' must be between 1 and 120." }
        $retries = 0
        if ($step.Contains('retry_on_transport_error')) { $retries = $step.retry_on_transport_error }
        if ($retries -isnot [int] -and $retries -isnot [long]) { throw "retry_on_transport_error for '$($step.id)' must be an integer." }
        if ($retries -lt 0 -or $retries -gt 2) { throw "retry_on_transport_error for '$($step.id)' must be between 0 and 2." }
        if ($retries -gt 0 -and [string]$step.command -in $script:MutatingCommands) { throw "Mutating step '$($step.id)' cannot be retried automatically." }
        if ($step.Contains('payload') -and $step.payload -isnot [System.Collections.IDictionary]) { throw "payload for '$($step.id)' must be a JSON object." }
        if ($step.Contains('assertions') -and $step.assertions -isnot [array]) { throw "assertions for '$($step.id)' must be an array." }
        if ($step.Contains('wait_for')) {
            $wait = $step.wait_for
            if ($wait -isnot [System.Collections.IDictionary]) { throw "wait_for for '$($step.id)' must be an object." }
            foreach ($key in $wait.Keys) {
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
        }
        if ($step.Contains('run_if')) {
            $condition = $step.run_if
            if ($condition -isnot [System.Collections.IDictionary] -or [string]$condition.step -notin $priorIds -or [string]::IsNullOrWhiteSpace([string]$condition.path)) { throw "run_if for '$($step.id)' must reference a prior step and a response path." }
            foreach ($key in $condition.Keys) { if ($key -notin @('step','path','equals','exists','truthy')) { throw "Unsupported run_if property '$key' in '$($step.id)'." } }
            $conditionOps = @(@('equals','exists','truthy') | Where-Object { $condition.Contains($_) })
            if ($conditionOps.Count -ne 1) { throw "run_if for '$($step.id)' must specify exactly one of equals, exists, or truthy." }
        }
        if ($step.Contains('expect_error_code') -and [string]::IsNullOrWhiteSpace([string]$step.expect_error_code)) { throw "expect_error_code for '$($step.id)' must be a non-empty string." }
        if ($step.Contains('continue_on_failure') -and $step.continue_on_failure -isnot [bool]) { throw "continue_on_failure for '$($step.id)' must be a JSON boolean." }
        if ([string]$step.command -in $script:MutatingCommands) { $hasMutation = $true }
    }
    if ($hasMutation -and -not $sequence.requires_mutations) { throw 'Sequence contains mutating commands but requires_mutations is false.' }
    return [pscustomobject]@{ Sequence=$sequence; Path=$resolved; ContainsMutations=$hasMutation }
}

function Get-JsonPathValue($Object, [string]$Path, [ref]$Found) {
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
        foreach ($key in $Value.Keys) { $copy[$key] = Resolve-PayloadValue $Value[$key] $Previous }
        return ,$copy
    }
    if ($Value -is [array]) {
        $copy = @(); foreach ($item in $Value) { $copy += ,(Resolve-PayloadValue $item $Previous) }; return ,$copy
    }
    return ,$Value
}

function Test-Assertion($Response, $Assertion, [string]$StepId) {
    if ($Assertion -isnot [System.Collections.IDictionary] -or [string]::IsNullOrWhiteSpace([string]$Assertion.path)) {
        throw "Assertions for '$StepId' need a path."
    }
    $ops = @('equals','not_equals','exists','contains','greater_than','less_than','truthy')
    foreach ($key in $Assertion.Keys) { if ($key -notin (@('path') + $ops)) { throw "Unsupported assertion property '$key' in '$StepId'." } }
    $selected = @($ops | Where-Object { $Assertion.Contains($_) })
    if ($selected.Count -ne 1) { throw "Each assertion for '$StepId' must specify exactly one supported operator." }
    $found = $false
    $actual = Get-JsonPathValue $Response ([string]$Assertion.path) ([ref]$found)
    switch ($selected[0]) {
        'exists' { return ($found -eq [bool]$Assertion.exists) }
        'equals' {
            if (-not $found) { return $false }
            return ((ConvertTo-Json -InputObject $actual -Compress -Depth 20) -ceq (ConvertTo-Json -InputObject $Assertion.equals -Compress -Depth 20))
        }
        'not_equals' {
            if (-not $found) { return $true }
            return ((ConvertTo-Json -InputObject $actual -Compress -Depth 20) -cne (ConvertTo-Json -InputObject $Assertion.not_equals -Compress -Depth 20))
        }
        'contains' {
            if (-not $found) { return $false }
            if ($actual -is [string]) { return $actual.Contains([string]$Assertion.contains, [StringComparison]::OrdinalIgnoreCase) }
            if ($actual -is [array]) { return (@($actual | Where-Object { [string]$_ -ceq [string]$Assertion.contains }).Count -gt 0) }
            return $false
        }
        'greater_than' { return ($found -and [double]$actual -gt [double]$Assertion.greater_than) }
        'less_than' { return ($found -and [double]$actual -lt [double]$Assertion.less_than) }
        'truthy' {
            if (-not $found) { return (-not [bool]$Assertion.truthy) }
            $truth = $false
            if ($actual -is [bool]) { $truth = $actual }
            elseif ($actual -is [string]) { $truth = -not [string]::IsNullOrEmpty($actual) }
            elseif ($null -ne $actual) { $truth = ([double]$actual -ne 0) }
            return ($truth -eq [bool]$Assertion.truthy)
        }
    }
}

function Test-RunCondition($Condition, [hashtable]$Previous) {
    if (-not $Previous.ContainsKey([string]$Condition.step)) { return $false }
    $found = $false
    $actual = Get-JsonPathValue $Previous[[string]$Condition.step] ([string]$Condition.path) ([ref]$found)
    if ($Condition.Contains('exists')) { return ($found -eq [bool]$Condition.exists) }
    if ($Condition.Contains('truthy')) {
        $truth = $false
        if ($found -and $actual -is [bool]) { $truth=$actual }
        elseif ($found -and $actual -is [string]) { $truth=-not [string]::IsNullOrEmpty($actual) }
        elseif ($found -and $null -ne $actual) { $truth=([double]$actual -ne 0) }
        return ($truth -eq [bool]$Condition.truthy)
    }
    if (-not $found) { return $false }
    return ((ConvertTo-Json -InputObject $actual -Compress -Depth 20) -ceq (ConvertTo-Json -InputObject $Condition.equals -Compress -Depth 20))
}

function Invoke-SequenceStep($Step, [hashtable]$Previous, [string]$TempRoot, [string]$PowerShellPath, [string]$CancelSignal) {
    $payload = if ($Step.Contains('payload')) { Resolve-PayloadValue $Step.payload $Previous } else { [ordered]@{} }
    $payloadJson = ConvertTo-Json -InputObject $payload -Compress -Depth 20
    $retries = 0
    if ($Step.Contains('retry_on_transport_error')) { $retries = [int]$Step.retry_on_transport_error }
    $attemptLimit = 1 + $retries
    for ($attempt=1; $attempt -le $attemptLimit; $attempt++) {
        $responsePath = Join-Path $TempRoot ("{0}.{1}.json" -f $Step.id, $attempt)
        $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
        $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
        foreach ($argument in @('-NoProfile','-File',$script:ClientScript,'-Command',[string]$Step.command,
            '-TimeoutSeconds',[string]$Step.timeout_seconds,'-SaveJsonPath',$responsePath)) { [void]$start.ArgumentList.Add($argument) }
        if ($payload.Count -gt 0) { [void]$start.ArgumentList.Add('-PayloadJson'); [void]$start.ArgumentList.Add($payloadJson) }
        if ($script:ExchangeDirectory) { [void]$start.ArgumentList.Add('-ExchangeDirectory'); [void]$start.ArgumentList.Add($script:ExchangeDirectory) }
        elseif ($script:GameRoot) { [void]$start.ArgumentList.Add('-GameRoot'); [void]$start.ArgumentList.Add($script:GameRoot) }
        if ($CancelSignal) { [void]$start.ArgumentList.Add('-CancelFile'); [void]$start.ArgumentList.Add($CancelSignal) }
        $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
        try {
            [void]$process.Start()
            $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
            $processTimeoutMs = ([int]$Step.timeout_seconds + 8) * 1000
            if (-not $process.WaitForExit($processTimeoutMs)) {
                try { $process.Kill($true) } catch {}
                return [pscustomobject]@{ status='TIMEOUT'; response=$null; error='client process exceeded its bounded step deadline'; attempt=$attempt }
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
                return [pscustomobject]@{ status='ERROR'; response=$null; error=(if ($errText) {$errText.Trim()} else {$outText.Trim()}); attempt=$attempt }
            }
            return [pscustomobject]@{ status='RESPONSE'; response=$response; error=$null; attempt=$attempt; exit_code=$process.ExitCode }
        } finally { $process.Dispose() }
    }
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
        $remainingSeconds = [Math]::Max(1, [Math]::Ceiling(($deadline - [DateTime]::UtcNow).TotalSeconds))
        $pollStep.timeout_seconds = [int][Math]::Min([int]$Wait.timeout_seconds, $remainingSeconds)
        $invoked = Invoke-SequenceStep $pollStep $Previous $TempRoot $PowerShellPath $CancelSignal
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
            if (-not (Test-Assertion $lastResponse $assertion "$StepId.wait")) { $matched = $false; break }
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

try {
    $validated = Read-Sequence $SequencePath
    $sequence = $validated.Sequence
    $script:ClientScript = [IO.Path]::GetFullPath($ClientScript)
    if (-not (Test-Path -LiteralPath $script:ClientScript -PathType Leaf)) { throw "Bundled client script not found: $script:ClientScript" }
    if ($GameRoot -and $ExchangeDirectory) { throw 'Specify either -GameRoot or -ExchangeDirectory, not both.' }
    if ($GameRoot) { $script:GameRoot = [IO.Path]::GetFullPath($GameRoot) }
    if ($ExchangeDirectory) { $script:ExchangeDirectory = [IO.Path]::GetFullPath($ExchangeDirectory) }
    if ($CancelFile) { $script:CancelFile = [IO.Path]::GetFullPath($CancelFile) }
    if ($validated.ContainsMutations -and -not $ValidateOnly -and -not $AllowMutations) {
        throw 'This sequence mutates game state. Review its steps and rerun with -AllowMutations only in a dedicated test world.'
    }
    if ($ValidateOnly) {
        [pscustomobject]@{ valid=$true; name=$sequence.name; steps=$sequence.steps.Count; contains_mutations=$validated.ContainsMutations; max_duration_seconds=$sequence.max_duration_seconds } | ConvertTo-Json -Compress
        exit 0
    }
    $powerShell = (Get-Command pwsh -ErrorAction Stop).Source
    $tempRoot = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-sequence-" + [Guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($tempRoot)
    $started = [DateTime]::UtcNow
    $globalDeadline = $started.AddSeconds([int]$sequence.max_duration_seconds)
    $previous = @{}
    $results = [Collections.Generic.List[object]]::new()
    $overall = 'PASS'
    $skipRemaining = $false
    try {
        foreach ($step in $sequence.steps) {
            if ($skipRemaining) {
                $results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='SKIPPED'; reason='a prior step failed'; duration_ms=0 })
                continue
            }
            if ($script:CancelFile -and (Test-Path -LiteralPath $script:CancelFile -PathType Leaf)) {
                $results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='CANCELLED'; reason='sequence cancellation requested before this step'; duration_ms=0 })
                $overall='CANCELLED'; $skipRemaining=$true; continue
            }
            if ([DateTime]::UtcNow -ge $globalDeadline) {
                $results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='TIMEOUT'; reason='sequence deadline expired'; duration_ms=0 })
                $overall='TIMEOUT'; $skipRemaining=$true; continue
            }
            if ($step.Contains('run_if') -and -not (Test-RunCondition $step.run_if $previous)) {
                $results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status='SKIPPED'; reason='run_if condition was false or its source was unavailable'; duration_ms=0 })
                if ($overall -eq 'PASS') { $overall='UNAVAILABLE' }
                continue
            }
            $stepStarted=[DateTime]::UtcNow
            $invoked=Invoke-SequenceStep $step $previous $tempRoot $powerShell $script:CancelFile
            $status=$invoked.status; $reason=$invoked.error; $response=$invoked.response
            $waitReport = $null
            if ($status -eq 'CANCELLED') {
                $reason = 'sequence cancellation requested'
            } elseif ($status -eq 'RESPONSE') {
                $errorCode=[string]$response.error_code
                if ($errorCode -eq 'cancelled') {
                    $status='CANCELLED'; $reason='sequence cancellation requested'
                } elseif ($response.ok -eq $true) {
                    if ($step.Contains('expect_error_code')) { $status='FAIL'; $reason="expected error '$($step.expect_error_code)', received success" }
                    else { $status='PASS' }
                } elseif ($step.Contains('expect_error_code') -and $errorCode -ceq [string]$step.expect_error_code) {
                    $status='PASS'; $reason="expected error $errorCode"
                } elseif ($errorCode -in $script:UnavailableErrors) {
                    $status='UNAVAILABLE'; $reason="command unavailable: $errorCode"
                } else {
                    $status='FAIL'; $reason="plugin rejected request: $errorCode"
                }
                $previous[[string]$step.id]=$response
                if ($status -eq 'PASS' -and $step.Contains('assertions')) {
                    foreach ($assertion in $step.assertions) {
                        if (-not (Test-Assertion $response $assertion ([string]$step.id))) {
                            $status='FAIL'; $reason="assertion failed at '$($assertion.path)'"; break
                        }
                    }
                }
                if ($status -eq 'PASS' -and $step.Contains('wait_for')) {
                    $waitReport = Invoke-WaitForCondition $step.wait_for $previous ([string]$step.id) $tempRoot $powerShell $globalDeadline $script:CancelFile
                    if ($waitReport.status -ne 'PASS') {
                        $status = $waitReport.status
                        $reason = $waitReport.reason
                    } else {
                        $response['wait_response'] = $waitReport.response
                        $response['wait_polls'] = $waitReport.polls
                        $response['wait_elapsed_ms'] = $waitReport.duration_ms
                        $previous[[string]$step.id] = $response
                    }
                }
            }
            $results.Add([pscustomobject]@{ id=$step.id; command=$step.command; status=$status; reason=$reason; attempt=$invoked.attempt; duration_ms=[int]([DateTime]::UtcNow-$stepStarted).TotalMilliseconds; response=$response; wait_for=$waitReport })
            if ($status -eq 'CANCELLED') { $overall='CANCELLED'; $skipRemaining=$true; continue }
            if ($status -notin @('PASS') ) {
                $overall = if ($status -eq 'TIMEOUT') { 'TIMEOUT' } elseif ($status -eq 'UNAVAILABLE' -and $overall -eq 'PASS') { 'UNAVAILABLE' } else { 'FAIL' }
                $continueOnFailure = $false
                if ($step.Contains('continue_on_failure')) { $continueOnFailure = [bool]$step['continue_on_failure'] }
                if (-not $continueOnFailure) { $skipRemaining=$true }
            }
        }
    } finally {
        $resolvedTemp=[IO.Path]::GetFullPath($tempRoot); $tempParent=[IO.Path]::GetFullPath([IO.Path]::GetTempPath())
        if ($resolvedTemp.StartsWith($tempParent,[StringComparison]::OrdinalIgnoreCase) -and
            (Split-Path -Parent $resolvedTemp) -eq $tempParent.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
            Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
        } else { throw 'Refusing to remove sequence temp data outside the system temp directory.' }
    }
    $report=[pscustomobject]@{ sequence=$sequence.name; sequence_version=1; status=$overall; started_utc=$started.ToString('o'); duration_ms=[int]([DateTime]::UtcNow-$started).TotalMilliseconds; steps=$results.ToArray() }
    $reportJson=ConvertTo-Json -InputObject $report -Depth 30
    if ($ResultPath) {
        $resultFull=[IO.Path]::GetFullPath($ResultPath); $parent=Split-Path -Parent $resultFull
        if ($parent -and -not(Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
        [IO.File]::WriteAllText($resultFull,$reportJson,[Text.UTF8Encoding]::new($false))
    }
    $report | Select-Object sequence,status,duration_ms,@{n='passed';e={@($_.steps|Where-Object status -eq 'PASS').Count}},@{n='failed';e={@($_.steps|Where-Object status -in @('FAIL','ERROR','TIMEOUT')).Count}},@{n='cancelled';e={@($_.steps|Where-Object status -eq 'CANCELLED').Count}},@{n='unavailable';e={@($_.steps|Where-Object status -eq 'UNAVAILABLE').Count}} | ConvertTo-Json -Compress
    if ($overall -notin @('PASS','UNAVAILABLE')) { exit 1 }
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    if ($_.ScriptStackTrace) { [Console]::Error.WriteLine($_.ScriptStackTrace) }
    exit 1
}
