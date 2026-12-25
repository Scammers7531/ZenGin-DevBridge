[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$SuitePath,
    [Parameter(Mandatory)][string]$ResultDirectory,
    [string]$GameRoot,
    [switch]$AllowMutations,
    [int]$BaselineSlot = -1,
    [string]$BaselineChecksJson,
    [string]$BaselineChecksBySlotJson,
    [switch]$ConfirmBaselineRestore,
    [switch]$ValidateOnly,
    [string]$CancelFile
)
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'DevBridge.TestArtifacts.psm1') -Force
. (Join-Path $PSScriptRoot 'DevBridge.IpcPolicy.ps1')
$runner = Join-Path $PSScriptRoot 'Invoke-DevBridgeTestSequence.ps1'
$client = Join-Path $PSScriptRoot 'Query-DevBridge.ps1'
$pwsh = (Get-Command pwsh -ErrorAction Stop).Source
$suiteFile = [IO.Path]::GetFullPath($SuitePath)
$suiteRoot = Split-Path -Parent $suiteFile
if ((Get-Item -LiteralPath $suiteFile).Length -gt 65536) { throw 'Suite exceeds 64 KiB.' }
$suite = Read-DevBridgeArtifact $suiteFile
if ($suite -isnot [System.Collections.IDictionary]) { throw 'Suite must be a JSON object.' }
foreach ($key in $suite.Keys) {
    if ($key -notin @('suite_version','name','max_duration_seconds','tests')) { throw "Unknown suite property $key." }
}
if ($suite.suite_version -ne 1 -or [string]::IsNullOrWhiteSpace($suite.name) -or $suite.name.Length -gt 100) { throw 'Invalid suite header.' }
if ($suite.max_duration_seconds -isnot [long] -and $suite.max_duration_seconds -isnot [int]) { throw 'Invalid suite duration.' }
if ($suite.max_duration_seconds -lt 1 -or $suite.max_duration_seconds -gt 7200) { throw 'Suite duration must be 1–7200 seconds.' }
if ($suite.tests -isnot [array] -or $suite.tests.Count -lt 1 -or $suite.tests.Count -gt 32) { throw 'Suite needs 1–32 tests.' }
$entries = [Collections.Generic.List[object]]::new()
$ids = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$total = 0
foreach ($test in $suite.tests) {
    foreach ($key in $test.Keys) { if ($key -notin @('id','sequence','repeat','parameters','expected_baseline_sha256','expected_baseline_world')) { throw "Unknown test property $key." } }
    if ($test.Contains('expected_baseline_sha256') -and [string]$test.expected_baseline_sha256 -notmatch '^[A-Fa-f0-9]{64}$') { throw 'Invalid expected baseline fingerprint.' }
    if ($test.Contains('expected_baseline_world') -and ($test.expected_baseline_world -isnot [string] -or
        [string]::IsNullOrWhiteSpace($test.expected_baseline_world) -or $test.expected_baseline_world.Length -gt 128)) { throw 'Invalid expected baseline world.' }
    if ([string]$test.id -notmatch '^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$' -or -not $ids.Add([string]$test.id)) { throw 'Invalid or duplicate test ID.' }
    if ([string]$test.sequence -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,100}\.json$') { throw 'Sequence must be a JSON filename in the suite directory.' }
    $path = Join-Path $suiteRoot $test.sequence
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing sequence $($test.sequence)." }
    $repeat = if ($test.Contains('repeat')) { $test.repeat } else { 1 }
    if (($repeat -isnot [long] -and $repeat -isnot [int]) -or $repeat -lt 1 -or $repeat -gt 10) { throw 'Repeat must be 1–10.' }
    if ($test.Contains('parameters') -and $test.parameters -isnot [System.Collections.IDictionary]) { throw 'Parameters must be an object.' }
    $args = @('-NoProfile','-File',$runner,'-SequencePath',$path,'-ValidateOnly')
    if ($test.Contains('parameters')) { $args += @('-ParametersJson',(ConvertTo-Json -InputObject $test.parameters -Compress -Depth 20)) }
    $validation = & $pwsh @args
    if ($LASTEXITCODE -ne 0) { throw "Invalid sequence $($test.sequence)." }
    $info = $validation | ConvertFrom-Json
    $total += [int]$repeat
    $slot = if ($null -ne $info.initial_save_slot) { [int]$info.initial_save_slot } else { $BaselineSlot }
    if ($BaselineSlot -ge 0 -and $null -ne $info.initial_save_slot -and $slot -ne $BaselineSlot) { throw 'Sequence and suite baseline slots conflict.' }
    $entries.Add([pscustomobject]@{ test=$test; path=$path; repeat=[int]$repeat; mutates=[bool]$info.contains_mutations; slot=$slot; requires_baseline=($null -ne $info.initial_save_slot -or $info.contains_mutations) })
}
if ($total -gt 64) { throw 'Suite exceeds 64 executions.' }
$mutations = @($entries | Where-Object mutates).Count -gt 0
if ($BaselineSlot -lt -1 -or $BaselineSlot -gt 999) { throw 'Invalid baseline slot.' }
function Test-BaselineChecks($Checks) {
    if ($Checks -isnot [array] -or $Checks.Count -gt 16) { throw 'Baseline checks must be an array of at most 16 checks.' }
    foreach ($check in $Checks) {
        if ($check -isnot [System.Collections.IDictionary] -or
            @($check.psbase.Keys | Where-Object { $_ -notin @('command','payload','path','equals') }).Count -or
            $check.command -notin @('player_state','inventory_list','daedalus_read','journal_read') -or
            $check.path -isnot [string] -or $check.path -notmatch '^[A-Za-z_][A-Za-z0-9_-]*(?:\.[A-Za-z_][A-Za-z0-9_-]*)*$' -or
            -not $check.Contains('equals') -or ($check.Contains('payload') -and $check.payload -isnot [System.Collections.IDictionary])) {
            throw 'Invalid baseline check.'
        }
    }
}
$baselineChecks = @()
$baselineChecksBySlot = @{}
if ($BaselineChecksJson) {
    if ($BaselineChecksJson.Length -gt 8192) { throw 'Baseline checks exceed 8 KiB.' }
    $baselineChecks = ConvertFrom-DevBridgeArtifactJson $BaselineChecksJson
    if ($baselineChecks -is [System.Collections.IDictionary]) { $baselineChecks = @($baselineChecks) }
    Test-BaselineChecks $baselineChecks
}
if ($BaselineChecksBySlotJson) {
    if ($BaselineChecksBySlotJson.Length -gt 32768) { throw 'Slot baseline checks exceed 32 KiB.' }
    $bySlot = ConvertFrom-DevBridgeArtifactJson $BaselineChecksBySlotJson
    if ($bySlot -isnot [System.Collections.IDictionary] -or $bySlot.psbase.Count -gt 64) { throw 'Invalid slot baseline checks.' }
    foreach ($slotKey in $bySlot.psbase.Keys) {
        if ([string]$slotKey -notmatch '^(0|[1-9][0-9]{0,2})$') { throw 'Invalid baseline check slot.' }
        Test-BaselineChecks ($bySlot[$slotKey])
        $baselineChecksBySlot[[int]$slotKey] = $bySlot[$slotKey]
    }
}
foreach ($entry in $entries) {
    if ($entry.requires_baseline -and $entry.slot -lt 0) { throw 'Mutating suites require a baseline slot.' }
}
if ($ValidateOnly) {
    @{ valid=$true; tests=$entries.Count; executions=$total; contains_mutations=$mutations } | ConvertTo-Json -Compress
    exit 0
}
if (-not $GameRoot) { throw '-GameRoot is required.' }
if (@($entries | Where-Object requires_baseline).Count -gt 0 -and (-not $AllowMutations -or -not $ConfirmBaselineRestore -or @($entries | Where-Object { $_.requires_baseline -and $_.slot -lt 0 }).Count -gt 0)) {
    throw 'Mutating suites require -AllowMutations, -BaselineSlot and -ConfirmBaselineRestore.'
}
$resultRoot = [IO.Path]::GetFullPath($ResultDirectory)
if ($GameRoot) {
    $saveRoot = [IO.Path]::GetFullPath((Join-Path $GameRoot 'saves')) + [IO.Path]::DirectorySeparatorChar
    if (($resultRoot + [IO.Path]::DirectorySeparatorChar).StartsWith($saveRoot,[StringComparison]::OrdinalIgnoreCase)) {
        throw 'Suite results must not be written into game saves.'
    }
}
if (Test-Path -LiteralPath $resultRoot) {
    if (@(Get-ChildItem -LiteralPath $resultRoot -Force).Count) { throw 'Result directory must be empty.' }
} else { [void][IO.Directory]::CreateDirectory($resultRoot) }
$deadline = [DateTime]::UtcNow.AddSeconds([int]$suite.max_duration_seconds)
$rows = [Collections.Generic.List[object]]::new()
$stopped = $false
function Invoke-Api([string]$Command, [hashtable]$Payload = @{}, [hashtable]$ClientOptions = @{}) {
    $raw = & $client -GameRoot $GameRoot -Command $Command -PayloadJson (ConvertTo-Json $Payload -Compress -Depth 12) -TimeoutSeconds 20 @ClientOptions
    if ($LASTEXITCODE -ne 0 -or -not $raw) { throw "IPC failure for $Command." }
    $answer = $raw | ConvertFrom-Json
    if (-not $answer.ok) { throw "API rejected $Command." }
    return $answer
}
$script:baselineFingerprints = @{}
$script:baselineWorlds = @{}
function Get-WorldGeneration($State) {
    if ([string]$State.vob_id -notmatch '^w([0-9]+)-v[0-9]+$') { throw 'World generation is unavailable.' }
    return $Matches[1]
}
function Confirm-BaselineState([int]$Slot, [string]$PreviousGeneration, [string]$WorldName) {
    if ([string]::IsNullOrWhiteSpace($WorldName)) { throw 'Baseline world identity is unavailable.' }
    if ($script:baselineWorlds.ContainsKey($Slot) -and $script:baselineWorlds[$Slot] -cne $WorldName) {
        throw "Restored world differs from the confirmed world for slot $Slot."
    }
    $state = Invoke-Api player_state
    if ((Get-WorldGeneration $state) -eq $PreviousGeneration) { throw 'World generation did not change after loading.' }
    if (-not $state.progression -or -not $state.progression.guild) { throw 'Baseline player state is unavailable.' }
    $items = @()
    $offset = 0
    do {
        $page = Invoke-Api inventory_list @{offset=$offset;limit=100}
        if (-not $page.available -or $page.total -gt 4096) { throw 'Baseline inventory is unavailable or exceeds the supported limit.' }
        $items += @($page.items | ForEach-Object { [ordered]@{instance=$_.instance;amount=$_.amount} })
        $offset += @($page.items).Count
        if ($offset -lt $page.total -and @($page.items).Count -eq 0) { throw 'Incomplete baseline inventory.' }
    } while ($offset -lt $page.total)
    $fingerprint = [ordered]@{ progression=$state.progression; items=@($items | Sort-Object { $_.instance }, { $_.amount }) } |
        ConvertTo-Json -Compress -Depth 20
    if ($script:baselineFingerprints.ContainsKey($Slot) -and $script:baselineFingerprints[$Slot] -cne $fingerprint) {
        throw "Restored player state differs from the confirmed baseline for slot $Slot."
    }
    $checks = @($baselineChecks)
    if ($baselineChecksBySlot.ContainsKey($Slot)) { $checks += @($baselineChecksBySlot[$Slot]) }
    foreach ($check in $checks) {
        $payload = if ($check.Contains('payload')) { $check.payload } else { @{} }
        $response = Invoke-Api $check.command $payload
        $value = $response
        foreach ($part in $check.path.Split('.')) {
            $property = $value.PSObject.Properties[$part]
            if ($null -eq $property) { throw "Baseline field is missing: $($check.path)." }
            $value = $property.Value
        }
        if ((ConvertTo-Json -InputObject $value -Compress -Depth 20) -cne
            (ConvertTo-Json -InputObject $check.equals -Compress -Depth 20)) {
            throw "Baseline check failed: $($check.command).$($check.path)."
        }
    }
    # A failed check must never establish a trusted fingerprint.
    $script:baselineFingerprints[$Slot] = $fingerprint
    $script:baselineWorlds[$Slot] = $WorldName
    return (Get-DevBridgeObjectHash $fingerprint)
}
function Get-ExchangeDirectory {
    $exchangeName = 'ZenGinDevBridge'
    $configPath = Join-Path $GameRoot 'ZenGinDevBridge.config.json'
    if (Test-Path -LiteralPath $configPath -PathType Leaf) {
        $configured = (Get-Content -LiteralPath $configPath -Raw -Encoding UTF8 | ConvertFrom-Json).exchange_directory
        if ($configured) { $exchangeName = [string]$configured }
    }
    return (Join-Path $GameRoot $exchangeName)
}
function Get-UnconfirmedRequests {
    $exchange = Get-ExchangeDirectory
    if (Test-Path -LiteralPath $exchange -PathType Container) { Get-DevBridgeUnconfirmedIds $exchange }
}
# Loading the confirmed baseline is the documented recovery from an unconfirmed mutation: it
# replaces the game state. The records of these requests stay in place until the operation,
# the slot, the generation, the world and the player state are verified, so an interrupted
# recovery keeps blocking every later client. Only the IDs known at the start are settled.
function Restore-ConfirmedBaseline($Entry) {
    $unconfirmed = @(Get-UnconfirmedRequests)
    $slot = [int]$Entry.slot
    $test = $Entry.test
    $hasReference = $test.Contains('expected_baseline_sha256') -or $script:baselineFingerprints.ContainsKey($slot) -or
        $baselineChecks.Count -gt 0 -or ($baselineChecksBySlot.ContainsKey($slot) -and $baselineChecksBySlot[$slot].Count -gt 0)
    if ($unconfirmed.Count -and -not $hasReference) {
        # A lost save_create may have changed the very save that would be loaded.
        foreach ($id in $unconfirmed) {
            $command = $null
            try { $command = [string](Get-Content -LiteralPath (Join-Path (Get-ExchangeDirectory) "unconfirmed.$id.json") -Raw -Encoding UTF8 | ConvertFrom-Json).owner.command } catch {}
            if (-not $command -or $command -ceq 'save_create') {
                throw "Unconfirmed request $id may have changed a save. Provide baseline checks or an expected fingerprint, or decide with -AcknowledgeUnconfirmed."
            }
        }
    }
    $restored = Restore-Baseline $slot $unconfirmed
    if ($test.Contains('expected_baseline_sha256') -and
        $restored.fingerprint_sha256 -cne ([string]$test.expected_baseline_sha256).ToUpperInvariant()) {
        throw 'Restored baseline does not match the recorded fingerprint; stopping before scenario mutations.'
    }
    if ($test.Contains('expected_baseline_world') -and $restored.world_name -cne $test.expected_baseline_world) {
        throw 'Restored world does not match the recorded world; stopping before scenario mutations.'
    }
    # A late response may have settled some of them during the recovery.
    $open = @(Get-UnconfirmedRequests | Where-Object { $_ -cin $unconfirmed })
    if ($open.Count) { $null = Invoke-Api ping @{} @{ AcknowledgeUnconfirmed=$open; BaselineRestored=$true } }
    $restored['acknowledged_unconfirmed'] = $unconfirmed
    return $restored
}
function Restore-Baseline([int]$Slot, [string[]]$Unconfirmed) {
    $recovery = if ($Unconfirmed.Count) { @{ RecoverUnconfirmed=$Unconfirmed } } else { @{} }
    $previousGeneration = Get-WorldGeneration (Invoke-Api player_state)
    $menu = Invoke-Api menu_state
    if (-not $menu.active) {
        # Use the game-local API. No operating-system keyboard events are sent.
        $exe = [IO.Path]::GetFullPath((Join-Path $GameRoot 'System/Gothic2.exe'))
        if (-not (Test-Path -LiteralPath (Join-Path $GameRoot '.devbridge-testbed') -PathType Leaf)) {
            throw 'Menu opening requires an explicitly marked isolated testbed.'
        }
        $games = @(Get-Process -Name Gothic2 -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe })
        if ($games.Count -ne 1) { throw 'Cannot identify one isolated game process.' }
        $null = Invoke-Api menu_open @{open_main_menu=$true;confirm_open_main_menu=$true} $recovery
        $until = [DateTime]::UtcNow.AddSeconds(15)
        do {
            Start-Sleep -Milliseconds 500
            $menu = Invoke-Api menu_state
        } while (-not $menu.active -and [DateTime]::UtcNow -lt $until)
        if (-not $menu.active) { throw 'The isolated game did not open its menu.' }
    }
    if ($menu.menu_id -notmatch 'LOAD|LADEN') {
        $list = Invoke-Api menu_list
        $load = @($list.items | Where-Object { $_.item_id -match 'LOAD|LADEN' -and $_.visible -and $_.selectable -and -not $_.disabled })
        if ($load.Count -ne 1) { throw 'Cannot identify one available load menu item.' }
        $null = Invoke-Api menu_select @{menu_id=$list.menu_id;item_id=$load[0].item_id} $recovery
        $null = Invoke-Api menu_open @{confirm_item_id=$load[0].item_id} $recovery
        $until = [DateTime]::UtcNow.AddSeconds(15)
        do {
            Start-Sleep -Milliseconds 500
            $menu = Invoke-Api menu_state
        } while ($menu.menu_id -notmatch 'LOAD|LADEN' -and [DateTime]::UtcNow -lt $until)
        if ($menu.menu_id -notmatch 'LOAD|LADEN') { throw 'Load menu was not confirmed.' }
    }
    $id = 'suite-' + [Guid]::NewGuid().ToString('N')
    $null = Invoke-Api save_load @{ slot=$Slot; confirm_load_slot=$Slot; operation_id=$id } $recovery
    $until = [DateTime]::UtcNow.AddSeconds(90)
    do {
        Start-Sleep -Seconds 2
        $loaded = $false
        try {
            $status = Invoke-Api save_status
            if ($status.last_operation.operation_id -eq $id -and $status.last_operation.slot -eq $Slot -and
                $status.last_operation.status -eq 'completed' -and $status.last_operation.result_confirmed -eq $true) {
                $state = Invoke-Api game_state
                if ($state.player_ready -and $state.game_running -and -not $state.active_menu) {
                    $loaded = $true
                }
            }
            if ($status.last_operation.operation_id -eq $id -and $status.last_operation.status -in @('failed','cancelled')) { break }
        } catch {
            # Loading can temporarily block the game thread. Retry only these read-only
            # observations, within the original deadline, without replacing pending IPC.
        }
        if ($loaded) {
            if ([string]::IsNullOrWhiteSpace([string]$state.world_name)) { throw 'Loaded world identity is unavailable.' }
            $fingerprintHash = Confirm-BaselineState $Slot $previousGeneration ([string]$state.world_name)
            return @{ operation_id=$id; slot=$Slot; status='confirmed'
                fingerprint_sha256=$fingerprintHash;
                world_name=[string]$state.world_name;
                engine_load_returned=$status.last_operation.engine_load_returned;
                world_generation_changed=$true; additional_checks=($baselineChecks.Count + $(if ($baselineChecksBySlot.ContainsKey($Slot)) { $baselineChecksBySlot[$Slot].Count } else { 0 })) }
        }
    } while ([DateTime]::UtcNow -lt $until)
    throw 'Baseline restore was not confirmed; stopping the suite.'
}
$started = [DateTime]::UtcNow
$statisticsSteps = @{}
try {
    $ping = Invoke-Api ping
    $dllPath = Join-Path $GameRoot 'System/Autorun/ZenGinDevBridge.dll'
    $dllHash = if (Test-Path -LiteralPath $dllPath -PathType Leaf) { (Get-FileHash -LiteralPath $dllPath -Algorithm SHA256).Hash } else { $null }
    foreach ($entry in $entries) {
        for ($iteration=1; $iteration -le $entry.repeat; $iteration++) {
            $id = [string]$entry.test.id
            $row = [ordered]@{ id=$id; iteration=$iteration; status='NOT RUN'; reason=$null; report=$null }
            if ($stopped -or [DateTime]::UtcNow -ge $deadline -or ($CancelFile -and (Test-Path -LiteralPath $CancelFile))) {
                $row.reason='Suite stopped, cancelled or timed out.'
                $rows.Add($row); continue
            }
            $reportPath = Join-Path $resultRoot ("{0}-{1}.json" -f $id,$iteration)
            $cancelPath = Join-Path $resultRoot ("{0}-{1}.cancel" -f $id,$iteration)
            $baselineReady = $false
            try {
                if ($entry.requires_baseline) {
                    $row['baseline_before']=Restore-ConfirmedBaseline $entry

                    $baselineReady=$true
                }
                $args = @('-NoProfile','-File',$runner,'-SequencePath',$entry.path,'-GameRoot',$GameRoot,'-ResultPath',$reportPath,'-CancelFile',$cancelPath)
                if ($entry.mutates) { $args += '-AllowMutations' }
                if ($baselineReady) { $args += '-BaselineRestored' }
                if ($entry.test.Contains('parameters')) { $args += @('-ParametersJson',(ConvertTo-Json -InputObject $entry.test.parameters -Compress -Depth 20)) }
                $start = [Diagnostics.ProcessStartInfo]::new($pwsh)
                $start.UseShellExecute=$false
                $start.RedirectStandardOutput=$true; $start.RedirectStandardError=$true
                foreach ($arg in $args) { [void]$start.ArgumentList.Add([string]$arg) }
                $process = [Diagnostics.Process]::new(); $process.StartInfo=$start
                try {
                    [void]$process.Start()
                    $out = $process.StandardOutput.ReadToEndAsync(); $err = $process.StandardError.ReadToEndAsync()
                    $cancelAt = $null
                    while (-not $process.WaitForExit(250)) {
                        if ([DateTime]::UtcNow -ge $deadline -or ($CancelFile -and (Test-Path -LiteralPath $CancelFile))) {
                            if (-not $cancelAt) { [IO.File]::WriteAllText($cancelPath,'cancel'); $cancelAt=[DateTime]::UtcNow }
                            if (([DateTime]::UtcNow-$cancelAt).TotalSeconds -gt 150) { $process.Kill($true); throw 'Runner did not stop after cancellation; outcome unknown.' }
                        }
                    }
                    if (-not (Test-Path -LiteralPath $reportPath)) { throw ("Runner failed: " + $err.GetAwaiter().GetResult()) }
                } finally { $process.Dispose() }
                $report = Read-DevBridgeArtifact $reportPath
                $statisticsSteps["$id/$iteration"] = @(
                    foreach ($step in $report.steps) {
                        @{ id=$step.id; status=$step.status; reason=$step.reason }
                    }
                )
                $row.status = switch ($report.status) {
                    'PASS' { 'PASS' } 'FAIL' { 'FAIL' } 'UNAVAILABLE' { 'PARTIAL' }
                    'SKIPPED' { 'SKIPPED' } default { 'ERROR' }
                }
                $row.reason = [string]$report.status
                $row['duration_ms'] = $report.duration_ms
                $row['sequence_sha256'] = $report.sequence_sha256
                $row['parameters'] = $report.parameters
                $row.report = Split-Path -Leaf $reportPath
                if ($report.status -in @('AMBIGUOUS','CANCELLED','TIMEOUT','ERROR')) { $stopped=$true }
            } catch {
                $row.status='ERROR'; $row.reason=$_.Exception.Message; $stopped=$true
            } finally {
                if ($baselineReady) {
                    try { $row['baseline_after']=Restore-ConfirmedBaseline $entry }
                    catch { $row.status='ERROR'; $row.reason="Restore failed: $($_.Exception.Message)"; $stopped=$true }
                }
            }
            $rows.Add($row)
        }
    }
} catch {
    $stopped=$true
    $rows.Add([ordered]@{ id='infrastructure'; iteration=0; status='ERROR'; reason=$_.Exception.Message; report=$null })
}
$summary = [ordered]@{ suite=$suite.name; started_utc=$started.ToString('o'); duration_ms=[int]([DateTime]::UtcNow-$started).TotalMilliseconds
    plugin_version=$ping.plugin_version; protocol_version=$ping.protocol_version; dll_sha256=$dllHash; stopped=$stopped; results=$rows.ToArray() }
$summary.counts = [ordered]@{}
foreach ($status in @('PASS','FAIL','PARTIAL','SKIPPED','ERROR','NOT RUN')) { $summary.counts[$status]=@($rows | Where-Object { $_.status -eq $status }).Count }
$summary['report_version'] = 2
$reportedSlotChecks = [ordered]@{}
foreach ($key in $baselineChecksBySlot.Keys) { $reportedSlotChecks[[string]$key] = $baselineChecksBySlot[$key] }
$summary['baseline_checks'] = @{ common=$baselineChecks; by_slot=$reportedSlotChecks }
$statisticsRows = @(
    foreach ($row in $rows) {
        $key = "$($row.id)/$($row.iteration)"
        @{ status=$row.status; duration_ms=$row.duration_ms; reason=$row.reason; steps=$statisticsSteps[$key] }
    }
)
$summary['aggregate'] = [ordered]@{ runs=Get-DevBridgeRunStats $statisticsRows; per_test=@{} }
$groups = @{}
for ($i=0; $i -lt $rows.Count; $i++) {
    $row = $rows[$i]
    $key = [string]$row['id']
    if (-not $groups.ContainsKey($key)) { $groups[$key] = [Collections.Generic.List[object]]::new() }
    $groups[$key].Add($statisticsRows[$i])
}
foreach ($key in $groups.Keys) { $summary.aggregate.per_test[$key] = Get-DevBridgeRunStats $groups[$key].ToArray() }
[IO.File]::WriteAllText((Join-Path $resultRoot 'suite.json'),(ConvertTo-Json $summary -Depth 20),[Text.UTF8Encoding]::new($false))
$lines = @("# $($suite.name)",'', '| Test | Run | Status | Reason |','|---|---:|---|---|')
foreach ($row in $rows) { $lines += "| $($row.id) | $($row.iteration) | $($row.status) | $(([string]$row.reason) -replace '[\r\n|]',' ') |" }
[IO.File]::WriteAllText((Join-Path $resultRoot 'suite.md'),($lines -join "`n"),[Text.UTF8Encoding]::new($false))
$summary | ConvertTo-Json -Compress -Depth 20
if ($summary.counts.FAIL -or $summary.counts.ERROR -or $summary.counts.PARTIAL -or $summary.counts.'NOT RUN') { exit 1 }
exit 0
