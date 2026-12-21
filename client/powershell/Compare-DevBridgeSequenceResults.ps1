[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$BeforePath,
    [Parameter(Mandatory)][string]$AfterPath,
    [string]$ReportPath,
    [string]$SummaryPath,
    [ValidateRange(0,3600000)][int]$DurationToleranceMs = 0
)
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'DevBridge.TestArtifacts.psm1') -Force

function Read-ComparisonInput([string]$Path) {
    $full = [IO.Path]::GetFullPath($Path)
    $document = Read-DevBridgeArtifact $full
    $cases = [ordered]@{}
    $valid = @('PASS','RESUMED','FAIL','PARTIAL','SKIPPED','NOT RUN','ERROR','TIMEOUT','CANCELLED','AMBIGUOUS','UNAVAILABLE')
    function Add-Case([string]$Id, $Result) {
        if ([string]::IsNullOrWhiteSpace($Id) -or $cases.Contains($Id)) { throw "Missing or duplicate test identifier '$Id'." }
        if ([string]$Result.status -notin $valid) { throw "Invalid status for '$Id'." }
        $steps = [ordered]@{}
        foreach ($step in @($Result.steps)) {
            if ($null -eq $step) { continue }
            $sid = [string]$step.id
            if (-not $sid -or $steps.Contains($sid) -or [string]$step.status -notin $valid) { throw "Invalid or duplicate step in '$Id'." }
            $steps[$sid] = $step
        }
        $cases[$Id] = @{ result=$Result; steps=$steps }
    }
    if ($document.Contains('results') -and $document.Contains('suite')) {
        foreach ($row in $document.results) {
            $id = [string]$row.id
            if (-not $id -or $row.iteration -lt 1) { throw 'Invalid suite result identity.' }
            $key = "$id/$($row.iteration)"
            $result = @{ status=$row.status; steps=@(); duration_ms=$null; baseline=$row.baseline_before; reason=$row.reason }
            if ($row.report) {
                if ([string]$row.report -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]*\.json$') { throw 'Unsafe suite report reference.' }
                $child = Read-DevBridgeArtifact (Join-Path (Split-Path -Parent $full) $row.report)
                if (-not $child.Contains('steps') -or -not $child.Contains('status')) { throw 'Invalid referenced sequence report.' }
                $result = $child
                $result['baseline'] = if ($row.baseline_before) { @{ slot=$row.baseline_before.slot; fingerprint_sha256=$row.baseline_before.fingerprint_sha256 } } else { $null }
            }
            Add-Case $key $result
        }
    } elseif ($document.Contains('steps') -and $document.Contains('status') -and $document.sequence) {
        Add-Case ([string]$document.sequence) $document
    } else { throw 'Expected a sequence or suite report.' }
    if (-not $cases.Count) { throw 'Report contains no test cases.' }
    return @{ document=$document; cases=$cases }
}

$before = Read-ComparisonInput $BeforePath
$after = Read-ComparisonInput $AfterPath
$regressions = [Collections.Generic.List[object]]::new()
$infrastructure = [Collections.Generic.List[object]]::new()
$fixes = [Collections.Generic.List[object]]::new()
$changes = [Collections.Generic.List[object]]::new()
$assertions = [Collections.Generic.List[object]]::new()
$addedSteps = [Collections.Generic.List[object]]::new()
$removedSteps = [Collections.Generic.List[object]]::new()
$timings = [Collections.Generic.List[object]]::new()
$warnings = [Collections.Generic.List[object]]::new()
$added = @($after.cases.Keys | Where-Object { -not $before.cases.Contains($_) })
$removed = @($before.cases.Keys | Where-Object { -not $after.cases.Contains($_) })
$infra = @('ERROR','TIMEOUT','CANCELLED','AMBIGUOUS','UNAVAILABLE','SKIPPED','NOT RUN','PARTIAL')
$infraKinds = @('transport','client','precondition','timeout','cancelled')
foreach ($id in $before.cases.Keys) {
    if (-not $after.cases.Contains($id)) { continue }
    $a = $before.cases[$id]; $b = $after.cases[$id]
    foreach ($field in @('parameters','sequence_sha256','baseline','environment')) {
        $av = $a.result[$field]; $bv = $b.result[$field]
        if ($null -eq $av -or $null -eq $bv) {
            if ($field -in @('baseline','environment')) { $warnings.Add(@{ test=$id; field=$field; reason='comparison evidence unavailable' }) }
        } elseif ((Get-DevBridgeObjectHash $av) -cne (Get-DevBridgeObjectHash $bv)) {
            $warnings.Add(@{ test=$id; field=$field; reason='values differ; comparison may be invalid' })
        }
    }
    foreach ($sid in $a.steps.Keys) {
        if (-not $b.steps.Contains($sid)) { $removedSteps.Add(@{ test=$id; step=$sid }); continue }
        $old = $a.steps[$sid]; $new = $b.steps[$sid]
        $was = [string]$old.status; $now = [string]$new.status
        if ($was -ne $now) {
            $row = @{ test=$id; id=$sid; before=$was; after=$now; reason=$new.reason }
            if ($now -eq 'FAIL' -and [string]$new.failure_kind -in $infraKinds) { $infrastructure.Add($row) }
            elseif ($was -in @('PASS','RESUMED') -and $now -eq 'FAIL') { $regressions.Add($row) }
            elseif ($now -in $infra -or $was -in $infra) { $infrastructure.Add($row) }
            elseif ($was -eq 'FAIL' -and $now -in @('PASS','RESUMED')) { $fixes.Add($row) }
            else { $changes.Add($row) }
        }
        if ($null -ne $old.duration_ms -and $null -ne $new.duration_ms) {
            $delta = [long]$new.duration_ms - [long]$old.duration_ms
            if ([Math]::Abs($delta) -gt $DurationToleranceMs) {
                $timings.Add(@{ test=$id; step=$sid; before_ms=$old.duration_ms; after_ms=$new.duration_ms; delta_ms=$delta })
            }
        }
        $aa = @($old.assertions | Where-Object { $null -ne $_ })
        $ba = @($new.assertions | Where-Object { $null -ne $_ })
        for ($i=0; $i -lt [Math]::Max($aa.Count,$ba.Count); $i++) {
            $ah = if ($i -lt $aa.Count) { Get-DevBridgeObjectHash $aa[$i] } else { $null }
            $bh = if ($i -lt $ba.Count) { Get-DevBridgeObjectHash $ba[$i] } else { $null }
            if ($ah -ne $bh) { $assertions.Add(@{ test=$id; step=$sid; index=$i; before=if ($i -lt $aa.Count) {$aa[$i]} else {$null}; after=if ($i -lt $ba.Count) {$ba[$i]} else {$null} }) }
        }
    }
    foreach ($sid in $b.steps.Keys) { if (-not $a.steps.Contains($sid)) { $addedSteps.Add(@{ test=$id; step=$sid }) } }
    $was = [string]$a.result.status; $now = [string]$b.result.status
    $failureIsInfrastructure = @($b.steps.Values | Where-Object { $_.status -eq 'FAIL' -and $_.failure_kind -in $infraKinds }).Count -gt 0 -and
        @($b.steps.Values | Where-Object { $_.status -eq 'FAIL' -and $_.failure_kind -notin $infraKinds }).Count -eq 0
    if ($was -in @('PASS','RESUMED') -and $now -eq 'FAIL' -and $failureIsInfrastructure) {
        $infrastructure.Add(@{ test=$id; id=$null; before=$was; after=$now; reason='Infrastructure failure in sequence' })
    } elseif ($was -in @('PASS','RESUMED') -and $now -eq 'FAIL' -and
        @($regressions | Where-Object { $_.test -eq $id }).Count -eq 0) {
        $regressions.Add(@{ test=$id; id=$null; before=$was; after=$now; reason=$b.result.reason })
    } elseif ($now -in $infra -and $was -ne $now) {
        $infrastructure.Add(@{ test=$id; id=$null; before=$was; after=$now; reason=$b.result.reason })
    } elseif ($was -ne $now -and $was -eq 'FAIL' -and $now -in @('PASS','RESUMED')) {
        $fixes.Add(@{ test=$id; id=$null; before=$was; after=$now; reason=$b.result.reason })
    } elseif ($was -ne $now -and $now -notin $infra) {
        $changes.Add(@{ test=$id; id=$null; before=$was; after=$now; reason=$b.result.reason })
    }
}
$report = [ordered]@{
    comparison_version=1; regressions=$regressions.ToArray(); fixes=$fixes.ToArray()
    infrastructure_changes=$infrastructure.ToArray(); other_status_changes=$changes.ToArray()
    added_tests=$added; removed_tests=$removed; added_steps=$addedSteps.ToArray(); removed_steps=$removedSteps.ToArray()
    assertion_changes=$assertions.ToArray(); timing_changes=$timings.ToArray(); comparability_warnings=$warnings.ToArray()
    regression_count=$regressions.Count; comparable=($warnings.Count -eq 0 -and $removed.Count -eq 0 -and $removedSteps.Count -eq 0 -and $infrastructure.Count -eq 0)
}
$json = ConvertTo-Json -InputObject $report -Depth 40
if ($ReportPath) { Write-DevBridgeArtifact $ReportPath $json }
if ($SummaryPath) {
    $lines = @('# Test result comparison','', "Functional regressions: $($regressions.Count)", "Infrastructure or incomplete changes: $($infrastructure.Count)", "Comparability warnings: $($warnings.Count)", "Added tests: $($added.Count); removed tests: $($removed.Count)", "Added steps: $($addedSteps.Count); removed steps: $($removedSteps.Count)", "Assertion changes: $($assertions.Count)", "Timing changes: $($timings.Count)", '')
    foreach ($r in $regressions) { $lines += "- $($r.test) / $($r.id): $($r.before) -> $($r.after)" }
    foreach ($w in $warnings) { $lines += "- $($w.test): $($w.field) — $($w.reason)" }
    Write-DevBridgeArtifact $SummaryPath ($lines -join [Environment]::NewLine)
}
$json
if ($regressions.Count) { exit 1 }
if ($infrastructure.Count -or $warnings.Count -or $removed.Count -or $removedSteps.Count) { exit 2 }
exit 0
