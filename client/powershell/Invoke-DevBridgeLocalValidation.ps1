[CmdletBinding()]
param(
    [string]$Catalog,
    [string]$GameRoot,
    [string]$ExchangeDirectory,
    [string]$ClientScript = (Join-Path $PSScriptRoot 'Query-DevBridge.ps1'),
    [string]$SequenceRunner = (Join-Path $PSScriptRoot 'Invoke-DevBridgeTestSequence.ps1'),
    [string]$RunRoot,
    [ValidateSet('smoke','readonly','standard','compat','full')][string]$Profile = 'readonly',
    [string[]]$Group,
    [string[]]$Scenario,
    [switch]$List,
    [switch]$DryRun,
    [switch]$ValidateCatalogOnly,
    [switch]$AllowMutations,
    [switch]$IncludeManual,
    [switch]$IncludeExperimental,
    [string]$RunId,
    [switch]$Resume,
    [switch]$RetryFailed,
    [string]$ScenarioParametersJson,
    [string]$DllPath,
    [string]$ExpectedDllSha256,
    [string]$ExpectedPluginVersion,
    [string]$SourceCommit,
    [string]$GothicVersion,
    [string]$UnionVersion,
    [switch]$StopOnFailure
)

# Master local validation runner. It selects scenarios from tests/runtime/catalog.json, checks the environment
# (plugin answers, permissions, parameters), runs each scenario through the EXISTING sequence runner and records
# evidence bound to the current plugin build. It never changes game permissions, never deletes anything outside its
# own run folder and never runs a mutating scenario without -AllowMutations.
# Statuses: PASS FAIL BLOCKED SKIPPED PARTIAL AMBIGUOUS NOT RUN
$ErrorActionPreference = 'Stop'
$script:RepoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
if (-not $Catalog) { $Catalog = Join-Path $script:RepoRoot 'tests/runtime/catalog.json' }
if (-not $RunRoot) { $RunRoot = Join-Path $script:RepoRoot 'build/validation-runs' }
# pwsh -File passes lists as one comma-separated string: normalise both selectors.
if ($Scenario) { $Scenario = @($Scenario | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ }) }
$GroupIds = @(); if ($Group) { $GroupIds = @($Group | ForEach-Object { $_ -split ',' } | Where-Object { $_.Trim() } | ForEach-Object { [int]$_.Trim() }) }
$script:Statuses = @('PASS','FAIL','BLOCKED','SKIPPED','PARTIAL','AMBIGUOUS','NOT RUN')
$script:ProfileRank = @{ smoke = 0; readonly = 1; standard = 2; compat = 2; full = 3 }
$script:TagRank = @{ smoke = 0; readonly = 1; standard = 2; compat = 2; full = 3 }

function Write-Utf8([string]$Path, [string]$Text) {
    $parent = Split-Path -Parent $Path
    if ($parent -and -not (Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
    [IO.File]::WriteAllText($Path, $Text, [Text.UTF8Encoding]::new($false))
}
function Resolve-RepoPath([string]$Root, [string]$Path) { [IO.Path]::GetFullPath([IO.Path]::Combine($Root, $Path)) }
function Get-Sha256([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant() }
function Read-JsonFile([string]$Path) { Get-Content -LiteralPath $Path -Raw -Encoding UTF8 | ConvertFrom-Json -AsHashtable }
function Get-Prop($Object, [string]$Name, $Default = $null) {
    if ($Object -is [System.Collections.IDictionary] -and $Object.Contains($Name)) { return $Object[$Name] }
    return $Default
}

function Get-CatalogProblems($Doc, [string]$Root) {
    $problems = [Collections.Generic.List[string]]::new()
    if ($Doc.catalog_version -ne 1) { $problems.Add('catalog_version must be 1') }
    $strict = [bool](Get-Prop $Doc 'strict' $true)
    $groupIds = @($Doc.groups | ForEach-Object { [int]$_.id })
    if ($strict -and (($groupIds | Sort-Object) -join ',') -ne ((1..20) -join ',')) { $problems.Add('groups must be exactly 1..20') }
    $seen = @{}
    foreach ($entry in $Doc.scenarios) {
        $id = [string]$entry.id
        if ($id -notmatch '^RTL-\d\d-\d\d$') { $problems.Add("bad scenario id '$id'") }
        if ($seen.ContainsKey($id)) { $problems.Add("duplicate scenario id $id") }
        $seen[$id] = $true
        if ([int]$entry.group -notin $groupIds) { $problems.Add("$id uses an unknown group") }
        if ($entry.risk -notin @('read_only','mutating')) { $problems.Add("$id has an invalid risk") }
        foreach ($lang in @('pl','en')) {
            if (-not $entry.title[$lang] -or -not $entry.goal[$lang] -or -not $entry.prerequisites[$lang]) { $problems.Add("$id lacks the $lang title/goal/prerequisites") }
        }
        switch ([string]$entry.kind) {
            'sequence' { if (-not (Test-Path -LiteralPath (Resolve-RepoPath $Root ([string]$entry.sequence)) -PathType Leaf)) { $problems.Add("$id sequence file is missing: $($entry.sequence)") } }
            'script' { if (-not (Test-Path -LiteralPath (Resolve-RepoPath $Root ([string]$entry.script)) -PathType Leaf)) { $problems.Add("$id script is missing: $($entry.script)") } }
            'manual' { }
            default { $problems.Add("$id has an unknown kind '$($entry.kind)'") }
        }
    }
    if ($strict) { foreach ($groupId in $groupIds) {
        if (@($Doc.scenarios | Where-Object { [int]$_.group -eq $groupId }).Count -eq 0) { $problems.Add("group $groupId has no scenario") }
    } }
    return $problems
}

function Get-ScenarioProfileRank($Entry) {
    $rank = 3
    foreach ($tag in @($Entry.profiles)) { if ($script:TagRank.ContainsKey([string]$tag) -and $script:TagRank[[string]$tag] -lt $rank) { $rank = $script:TagRank[[string]$tag] } }
    return $rank
}
function Select-Scenarios($Doc) {
    $selected = [Collections.Generic.List[object]]::new()
    foreach ($entry in $Doc.scenarios) {
        $include = $false
        if ($Scenario -and $Scenario.Count -gt 0) { $include = [string]$entry.id -in $Scenario }
        elseif ($GroupIds.Count -gt 0) { $include = [int]$entry.group -in $GroupIds }
        elseif ($Profile -eq 'compat') { $include = 'compat' -in @($entry.profiles) }
        elseif ($Profile -eq 'full') { $include = $true }
        else { $include = (Get-ScenarioProfileRank $entry) -le $script:ProfileRank[$Profile] }
        if ($include) { $selected.Add($entry) }
    }
    if ($Scenario) {
        $known = @($Doc.scenarios | ForEach-Object { [string]$_.id })
        foreach ($id in $Scenario) { if ($id -notin $known) { throw "Unknown scenario id: $id" } }
    }
    return $selected
}

function Get-SequenceCommands([string]$SequencePath) {
    $doc = Read-JsonFile $SequencePath
    $commands = [Collections.Generic.List[string]]::new()
    foreach ($listName in @('steps','cleanup_steps')) {
        if ($doc.Contains($listName)) { foreach ($step in $doc[$listName]) { $commands.Add([string]$step.command) } }
    }
    return @($commands | Select-Object -Unique)
}
function Get-SequenceDefaultParameters([string]$SequencePath) {
    $doc = Read-JsonFile $SequencePath
    if ($doc.Contains('parameters')) { return $doc.parameters }
    return @{}
}

function Invoke-ClientProcess([string[]]$ArgumentList, [int]$TimeoutSeconds) {
    $powerShell = (Get-Command pwsh -ErrorAction Stop).Source
    $start = [Diagnostics.ProcessStartInfo]::new($powerShell)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in (@('-NoProfile','-File') + $ArgumentList)) { [void]$start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
    try {
        [void]$process.Start()
        $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
            try { $process.Kill($true) } catch {}
            return [pscustomobject]@{ ExitCode = -1; TimedOut = $true; Out = ''; Err = "exceeded $TimeoutSeconds seconds" }
        }
        return [pscustomobject]@{ ExitCode = $process.ExitCode; TimedOut = $false; Out = $stdout.GetAwaiter().GetResult(); Err = $stderr.GetAwaiter().GetResult() }
    } finally { $process.Dispose() }
}

function Get-Ping {
    $tmp = Join-Path ([IO.Path]::GetTempPath()) ("devbridge-ping-" + [Guid]::NewGuid().ToString('N') + '.json')
    try {
        $pingArguments = @($ClientScript, '-Command', 'ping', '-TimeoutSeconds', '10', '-SaveJsonPath', $tmp)
        if ($ExchangeDirectory) { $pingArguments += @('-ExchangeDirectory', $ExchangeDirectory) } elseif ($GameRoot) { $pingArguments += @('-GameRoot', $GameRoot) }
        $result = Invoke-ClientProcess $pingArguments 25
        if ($result.TimedOut -or -not (Test-Path -LiteralPath $tmp)) { return $null }
        try { $response = Read-JsonFile $tmp } catch { return $null }
        if ($response.ok -ne $true) { return $null }
        return $response
    } finally { if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Force } }
}

function Get-CapabilityOn($Ping, [string]$Command) {
    $mutating = $Ping.capabilities.mutating
    if ($mutating -is [System.Collections.IDictionary] -and $mutating.Contains($Command)) { return [bool]$mutating[$Command] }
    return $true   # read-only commands have no gate
}

function Get-StatusLine($Status, [string]$Reason) { [ordered]@{ status = $Status; reason = $Reason } }

# ---- load catalog -------------------------------------------------------------------------------------------------
$Catalog = [IO.Path]::GetFullPath($Catalog)
if (-not (Test-Path -LiteralPath $Catalog -PathType Leaf)) { throw "Catalog not found: $Catalog" }
$doc = Read-JsonFile $Catalog
$problems = Get-CatalogProblems $doc $script:RepoRoot
if ($problems.Count -gt 0) {
    $problems | ForEach-Object { [Console]::Error.WriteLine("catalog problem: $_") }
    exit 2
}
if ($ValidateCatalogOnly) {
    [pscustomobject]@{ valid = $true; groups = @($doc.groups).Count; scenarios = @($doc.scenarios).Count } | ConvertTo-Json -Compress
    exit 0
}
$selected = Select-Scenarios $doc

if ($List) {
    foreach ($entry in $selected) {
        '{0}  G{1:00}  {2,-9} {3,-8} {4}' -f $entry.id, [int]$entry.group, $entry.risk, $(if ($entry.manual -or $entry.kind -eq 'manual') { 'manual' } elseif ($entry.experimental) { 'exper.' } else { '' }), $entry.title.en
    }
    '{0} of {1} scenarios selected (profile {2})' -f $selected.Count, @($doc.scenarios).Count, $Profile
    exit 0
}

if ($GameRoot -and $ExchangeDirectory) { throw 'Specify either -GameRoot or -ExchangeDirectory, not both.' }
if ($GameRoot) { $GameRoot = [IO.Path]::GetFullPath($GameRoot) }
if ($ExchangeDirectory) { $ExchangeDirectory = [IO.Path]::GetFullPath($ExchangeDirectory) }
$ClientScript = [IO.Path]::GetFullPath($ClientScript)
$SequenceRunner = [IO.Path]::GetFullPath($SequenceRunner)
$RunRoot = [IO.Path]::GetFullPath($RunRoot)
if (($Resume -or $RetryFailed) -and -not $RunId) { throw '-Resume and -RetryFailed require -RunId.' }
if ($Resume -and $RetryFailed) { throw 'Use either -Resume or -RetryFailed.' }
$scenarioParameters = @{}
if ($ScenarioParametersJson) {
    if ($ScenarioParametersJson.Length -gt 16384) { throw '-ScenarioParametersJson is too long.' }
    try { $scenarioParameters = $ScenarioParametersJson | ConvertFrom-Json -AsHashtable } catch { throw '-ScenarioParametersJson is not valid JSON.' }
    if ($scenarioParameters -isnot [System.Collections.IDictionary]) { throw '-ScenarioParametersJson must be a JSON object: {"RTL-07-01":{"from_waypoint":"..."}}.' }
}

# ---- run directory and state --------------------------------------------------------------------------------------
$existingRun = $false
if ($RunId) {
    if ($RunId -notmatch '^[A-Za-z0-9._-]{1,64}$') { throw 'RunId may contain only letters, digits, . _ - (max 64).' }
} else { $RunId = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0, 4) }
$runDir = Join-Path $RunRoot $RunId
$statePath = Join-Path $runDir 'run-state.json'
if (Test-Path -LiteralPath $statePath) { $existingRun = $true }
if (($Resume -or $RetryFailed) -and -not $existingRun) { throw "Run '$RunId' does not exist under $RunRoot." }
if ($existingRun -and -not ($Resume -or $RetryFailed)) { throw "Run '$RunId' already exists; use -Resume or -RetryFailed, or choose another -RunId." }

# ---- environment fingerprint --------------------------------------------------------------------------------------
$dllSha = $null
if ($DllPath) {
    $DllPath = [IO.Path]::GetFullPath($DllPath)
    if (-not (Test-Path -LiteralPath $DllPath -PathType Leaf)) { throw "DLL not found: $DllPath" }
    $dllSha = Get-Sha256 $DllPath
    if ($ExpectedDllSha256 -and $dllSha -ne $ExpectedDllSha256.ToUpperInvariant()) { throw "DLL SHA-256 $dllSha does not match -ExpectedDllSha256." }
}
$ping = $null
$preflightProblem = $null
if (-not $DryRun) {
    $ping = Get-Ping
    if (-not $ping) { $preflightProblem = 'the plugin did not answer ping (game not running, plugin not loaded, wrong -GameRoot/-ExchangeDirectory)' }
    elseif ($ExpectedPluginVersion -and ([string]$ping.plugin_version) -ne $ExpectedPluginVersion) {
        $preflightProblem = "plugin_version '$($ping.plugin_version)' differs from -ExpectedPluginVersion '$ExpectedPluginVersion'"
    }
}
$configSnapshot = $null
if ($GameRoot) {
    $configPath = Join-Path $GameRoot 'ZenGinDevBridge.config.json'
    if (Test-Path -LiteralPath $configPath -PathType Leaf) {
        $configSnapshot = [ordered]@{ sha256 = Get-Sha256 $configPath; content = (Get-Content -LiteralPath $configPath -Raw -Encoding UTF8) }
    }
}
$environment = [ordered]@{
    run_id = $RunId; created_utc = [DateTime]::UtcNow.ToString('o')
    dll_sha256 = $dllSha; source_commit = $SourceCommit; gothic_version = $GothicVersion; union_version = $UnionVersion
    plugin_version = $(if ($ping) { [string]$ping.plugin_version } else { $null }); protocol_version = $(if ($ping) { $ping.protocol_version } else { $null })
    capabilities = $(if ($ping) { $ping.capabilities } else { $null }); config_warnings = $(if ($ping -and $ping.capabilities) { $ping.capabilities.config_warnings } else { $null })
    plugin_config = $configSnapshot
    catalog_sha256 = Get-Sha256 $Catalog; runner_sha256 = Get-Sha256 $PSCommandPath
    sequence_runner_sha256 = $(if (Test-Path -LiteralPath $SequenceRunner) { Get-Sha256 $SequenceRunner } else { $null })
    host = [ordered]@{ os = [Runtime.InteropServices.RuntimeInformation]::OSDescription; powershell = $PSVersionTable.PSVersion.ToString() }
    options = [ordered]@{ profile = $Profile; allow_mutations = [bool]$AllowMutations; include_manual = [bool]$IncludeManual; include_experimental = [bool]$IncludeExperimental; dry_run = [bool]$DryRun }
}

$state = $null
if ($existingRun) {
    $state = Read-JsonFile $statePath
    $oldEnvironment = $state.environment
    if (-not $DryRun -and $ping) {
        if ($oldEnvironment.plugin_version -and [string]$oldEnvironment.plugin_version -ne [string]$ping.plugin_version) { throw "Run '$RunId' was recorded with plugin $($oldEnvironment.plugin_version); the game now reports $($ping.plugin_version). Results are bound to one build: start a new run." }
        if ($oldEnvironment.dll_sha256 -and $dllSha -and [string]$oldEnvironment.dll_sha256 -ne $dllSha) { throw "Run '$RunId' was recorded with another DLL (SHA-256 differs). Start a new run." }
    }
} else {
    $state = [ordered]@{ run_id = $RunId; environment = $environment; scenarios = [ordered]@{} }
    foreach ($entry in $selected) { $state.scenarios[[string]$entry.id] = [ordered]@{ status = 'NOT RUN'; reason = 'not started'; attempts = 0 } }
}
function Save-State { if (-not $DryRun) { Write-Utf8 $statePath (ConvertTo-Json -InputObject $state -Depth 40) } }

function Test-ShouldRun($Id) {
    if (-not $existingRun) { return $true }
    if (-not $state.scenarios.Contains($Id)) { $state.scenarios[$Id] = [ordered]@{ status = 'NOT RUN'; reason = 'added to run'; attempts = 0 } }
    $current = [string]$state.scenarios[$Id].status
    if ($Resume) { return $current -eq 'NOT RUN' }
    return $current -in @('FAIL','AMBIGUOUS')
}

# ---- decide and run ------------------------------------------------------------------------------------------------
function Resolve-Decision($Entry) {
    $id = [string]$Entry.id
    if ($Entry.Contains('blocked_reason')) { return Get-StatusLine 'BLOCKED' ([string]$Entry.blocked_reason) }
    if ($Entry.kind -eq 'manual') { return Get-StatusLine 'SKIPPED' 'manual procedure without automation: follow the scenario description in docs/LOCAL-VALIDATION-PLAN' }
    if ($Entry.manual -and -not $IncludeManual) { return Get-StatusLine 'SKIPPED' 'needs a person watching the game: rerun with -IncludeManual' }
    if ($Entry.experimental -and -not $IncludeExperimental) { return Get-StatusLine 'SKIPPED' 'experimental feature: rerun with -IncludeExperimental' }
    if ($Entry.risk -eq 'mutating' -and -not $AllowMutations) { return Get-StatusLine 'SKIPPED' 'changes game state: rerun with -AllowMutations in a dedicated test world' }
    if ($preflightProblem) { return Get-StatusLine 'BLOCKED' $preflightProblem }
    if ($DryRun) { return $null }
    if ($Entry.kind -eq 'sequence') {
        $sequencePath = Resolve-RepoPath $script:RepoRoot ([string]$Entry.sequence)
        $required = @($Entry.Contains('required_parameters') ? $Entry.required_parameters : @())
        $defaults = Get-SequenceDefaultParameters $sequencePath
        $overrides = Get-Prop $scenarioParameters $id @{}
        $missing = @()
        foreach ($name in $required) {
            $value = if ($overrides -is [System.Collections.IDictionary] -and $overrides.Contains($name)) { $overrides[$name] } else { $defaults[$name] }
            if ($null -eq $value -or ([string]$value).StartsWith('@CONFIGURE')) { $missing += $name }
        }
        if ($missing.Count -gt 0) { return Get-StatusLine 'BLOCKED' ("parameters not configured: " + ($missing -join ', ') + ' (use -ScenarioParametersJson)') }
        $disabled = @($Entry.Contains('requires_disabled') ? $Entry.requires_disabled : @())
        foreach ($command in (Get-SequenceCommands $sequencePath)) {
            if ($command -in $disabled) {
                if (Get-CapabilityOn $ping $command) { return Get-StatusLine 'BLOCKED' "scenario needs '$command' to be DISABLED in the local config, but it is enabled" }
            } elseif (-not (Get-CapabilityOn $ping $command)) {
                return Get-StatusLine 'BLOCKED' "permission off for '$command' (see ping capabilities; the runner never changes the config)"
            }
        }
        if (-not $ping.world_ready -and $Entry.group -ne 1) { return Get-StatusLine 'BLOCKED' 'no world is loaded (world_ready:false)' }
    } elseif ($Entry.kind -eq 'script') {
        if (-not $GameRoot) { return Get-StatusLine 'BLOCKED' 'script scenario needs -GameRoot' }
    }
    return $null
}

function Invoke-Scenario($Entry, [string]$AttemptDir) {
    $id = [string]$Entry.id
    $meta = [ordered]@{ id = $id; started_utc = [DateTime]::UtcNow.ToString('o') }
    [void][IO.Directory]::CreateDirectory($AttemptDir)
    if ($Entry.kind -eq 'script') {
        $scriptPath = Resolve-RepoPath $script:RepoRoot ([string]$Entry.script)
        $scriptArguments = @($scriptPath)
        foreach ($argument in @($Entry.script_args)) { $scriptArguments += ([string]$argument).Replace('{GameRoot}', $GameRoot) }
        $meta.command = 'pwsh -File ' + ($scriptArguments -join ' ')
        $result = Invoke-ClientProcess $scriptArguments 900
        Write-Utf8 (Join-Path $AttemptDir 'stdout.txt') $result.Out
        Write-Utf8 (Join-Path $AttemptDir 'stderr.txt') $result.Err
        $meta.exit_code = $result.ExitCode; $meta.ended_utc = [DateTime]::UtcNow.ToString('o')
        Write-Utf8 (Join-Path $AttemptDir 'meta.json') (ConvertTo-Json -InputObject $meta -Depth 10)
        if ($result.TimedOut) { return Get-StatusLine 'AMBIGUOUS' 'script exceeded 900 seconds' }
        if ($result.ExitCode -eq 0) { return Get-StatusLine 'PASS' 'script exited with 0' }
        return Get-StatusLine 'FAIL' "script exited with $($result.ExitCode)"
    }
    $sequencePath = Resolve-RepoPath $script:RepoRoot ([string]$Entry.sequence)
    $reportPath = Join-Path $AttemptDir 'report.json'
    $summaryPath = Join-Path $AttemptDir 'summary.md'
    $runnerArguments = @($SequenceRunner, '-SequencePath', $sequencePath, '-ClientScript', $ClientScript, '-ResultPath', $reportPath, '-SummaryPath', $summaryPath)
    if ($ExchangeDirectory) { $runnerArguments += @('-ExchangeDirectory', $ExchangeDirectory) } elseif ($GameRoot) { $runnerArguments += @('-GameRoot', $GameRoot) }
    if ($Entry.risk -eq 'mutating') { $runnerArguments += '-AllowMutations' }
    $overrides = Get-Prop $scenarioParameters $id $null
    if ($overrides -is [System.Collections.IDictionary] -and $overrides.Count -gt 0) {
        $runnerArguments += @('-ParametersJson', (ConvertTo-Json -InputObject $overrides -Compress))
    }
    $meta.command = 'Invoke-DevBridgeTestSequence ' + ($runnerArguments[1..($runnerArguments.Count - 1)] -join ' ')
    $result = Invoke-ClientProcess $runnerArguments 1800
    Write-Utf8 (Join-Path $AttemptDir 'runner-stdout.txt') $result.Out
    Write-Utf8 (Join-Path $AttemptDir 'runner-stderr.txt') $result.Err
    $meta.exit_code = $result.ExitCode; $meta.ended_utc = [DateTime]::UtcNow.ToString('o')
    Write-Utf8 (Join-Path $AttemptDir 'meta.json') (ConvertTo-Json -InputObject $meta -Depth 10)
    if ($result.TimedOut) { return Get-StatusLine 'AMBIGUOUS' 'sequence runner exceeded 1800 seconds; game state unknown' }
    if (-not (Test-Path -LiteralPath $reportPath -PathType Leaf)) { return Get-StatusLine 'FAIL' ("sequence runner produced no report: " + $result.Err.Trim()) }
    $report = Read-JsonFile $reportPath
    $overall = [string]$report.status
    $firstBad = $null
    foreach ($step in @($report.steps)) { if ([string]$step.status -notin @('PASS','RESUMED','SKIPPED')) { $firstBad = $step; break } }
    $isPrecondition = $firstBad -and ([string]$firstBad.id).StartsWith('pre_')
    switch ($overall) {
        'PASS' {
            if ($Entry.Contains('manual_checks')) { return Get-StatusLine 'PARTIAL' 'automated assertions passed; the manual visual checks listed for this scenario are still open' }
            $aggregate = Get-Prop $report 'aggregate' $null
            if ($aggregate -and @($aggregate.flaky_steps).Count -gt 0) { return Get-StatusLine 'PARTIAL' ('unstable steps: ' + (@($aggregate.flaky_steps) -join ', ')) }
            return Get-StatusLine 'PASS' 'all assertions passed'
        }
        'AMBIGUOUS' { return Get-StatusLine 'AMBIGUOUS' "step '$($firstBad.id)' changed state without a trustworthy response" }
        'UNAVAILABLE' { return Get-StatusLine 'BLOCKED' ("unavailable: " + $(if ($firstBad) { "step '$($firstBad.id)': $($firstBad.reason)" } else { 'capability off' })) }
        default {
            if ($isPrecondition) { return Get-StatusLine 'BLOCKED' "precondition '$($firstBad.id)' not met: $($firstBad.reason)" }
            if ($firstBad) { return Get-StatusLine 'FAIL' "step '$($firstBad.id)' ($($firstBad.failure_kind)): $($firstBad.reason)" }
            return Get-StatusLine 'FAIL' "sequence status $overall"
        }
    }
}

$aborted = $false
$abortReason = $null
foreach ($entry in $selected) {
    $id = [string]$entry.id
    if (-not (Test-ShouldRun $id)) { continue }
    if ($aborted) { $state.scenarios[$id] = [ordered]@{ status = 'BLOCKED'; reason = $abortReason; attempts = [int]$state.scenarios[$id].attempts }; continue }
    $record = $state.scenarios[$id]
    $decision = Resolve-Decision $entry
    if (-not $decision -and $DryRun) { $decision = Get-StatusLine 'NOT RUN' 'would run (dry run)' }
    if ($decision) {
        $record.status = $decision.status; $record.reason = $decision.reason
        Write-Host ("[{0}] {1}: {2}" -f $decision.status, $id, $decision.reason)
        continue
    }
    $record.attempts = [int]$record.attempts + 1
    $attemptDir = Join-Path (Join-Path (Join-Path $runDir 'scenarios') $id) ("attempt-{0:00}" -f $record.attempts)
    Write-Host ("[RUN ] {0}: {1}" -f $id, $entry.title.en)
    try { $outcome = Invoke-Scenario $entry $attemptDir }
    catch { $outcome = Get-StatusLine 'FAIL' ("runner error: " + $_.Exception.Message) }
    $record.status = $outcome.status; $record.reason = $outcome.reason
    $record.evidence = $attemptDir.Substring($runDir.Length).TrimStart('\','/')
    $record.finished_utc = [DateTime]::UtcNow.ToString('o')
    Write-Host ("[{0}] {1}: {2}" -f $outcome.status, $id, $outcome.reason)
    Save-State
    if ($entry.risk -eq 'mutating') {
        # The game must still answer after a mutating scenario, otherwise the rest of the run is meaningless.
        $after = Get-Ping
        if (-not $after) { $aborted = $true; $abortReason = "game stopped answering after $id; remaining scenarios were not run"; $record.status = 'AMBIGUOUS'; $record.reason = 'no ping after the scenario; ' + $record.reason }
    }
    if ($StopOnFailure -and $record.status -in @('FAIL','AMBIGUOUS')) { $aborted = $true; $abortReason = "stopped after $id (-StopOnFailure)" }
}
Save-State

# ---- summary -------------------------------------------------------------------------------------------------------
$counts = [ordered]@{}
foreach ($name in $script:Statuses) { $counts[$name] = 0 }
foreach ($entry in $selected) { $counts[[string]$state.scenarios[[string]$entry.id].status] = 1 + [int]$counts[[string]$state.scenarios[[string]$entry.id].status] }
$builder = [Text.StringBuilder]::new()
[void]$builder.AppendLine("# DevBridge local validation run $RunId")
[void]$builder.AppendLine()
[void]$builder.AppendLine("- plugin_version: $($state.environment.plugin_version)  protocol: $($state.environment.protocol_version)")
[void]$builder.AppendLine("- DLL SHA-256: $($state.environment.dll_sha256)")
[void]$builder.AppendLine("- source commit: $($state.environment.source_commit)  Gothic: $($state.environment.gothic_version)  Union: $($state.environment.union_version)")
[void]$builder.AppendLine("- profile: $Profile  mutations allowed: $([bool]$AllowMutations)  dry run: $([bool]$DryRun)")
[void]$builder.AppendLine('- counts: ' + (($counts.Keys | ForEach-Object { "$_=$($counts[$_])" }) -join ', '))
[void]$builder.AppendLine()
[void]$builder.AppendLine('| Scenario | Group | Status | Reason |')
[void]$builder.AppendLine('| --- | --- | --- | --- |')
foreach ($entry in $selected) {
    $record = $state.scenarios[[string]$entry.id]
    [void]$builder.AppendLine(('| {0} | {1} | {2} | {3} |' -f $entry.id, $entry.group, $record.status, ([string]$record.reason).Replace('|', '/')))
}
[void]$builder.AppendLine()
[void]$builder.AppendLine('A PASS here means only that the automated assertions held in this build on this machine. PARTIAL means manual checks remain. Nothing in this table was run unless its status says so.')
if (-not $DryRun) {
    Write-Utf8 (Join-Path $runDir 'environment.json') (ConvertTo-Json -InputObject $state.environment -Depth 40)
    Write-Utf8 (Join-Path $runDir 'summary.md') $builder.ToString()
    $history = [ordered]@{ run_id = $RunId; utc = [DateTime]::UtcNow.ToString('o'); plugin_version = $state.environment.plugin_version; dll_sha256 = $state.environment.dll_sha256; profile = $Profile; counts = $counts }
    [IO.File]::AppendAllText((Join-Path $RunRoot 'history.jsonl'), ((ConvertTo-Json -InputObject $history -Compress -Depth 10) + "`n"), [Text.UTF8Encoding]::new($false))
}
$counts | ConvertTo-Json -Compress
if ($counts['FAIL'] -gt 0 -or $counts['AMBIGUOUS'] -gt 0) { exit 1 }
if ($preflightProblem -and -not $DryRun) { exit 2 }
exit 0
