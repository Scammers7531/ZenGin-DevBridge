$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot '..\scripts\Assert-DevBridgeDiskSpace.ps1') `
    -Path @($PSScriptRoot, [IO.Path]::GetTempPath()) -Operation 'test'
$compareScript = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot 'Compare-DevBridgeSnapshots.ps1'))
$powerShell = (Get-Command pwsh -ErrorAction Stop).Source
$testRoot = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-snapshot-test-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($testRoot)

function Write-TestJson([string]$Name, $Value) {
    $path = Join-Path $testRoot $Name
    [IO.File]::WriteAllText($path, ($Value | ConvertTo-Json -Depth 20), [Text.UTF8Encoding]::new($false))
    return $path
}

function Invoke-Comparison([string]$Before, [string]$After, [string]$Rules, [string]$Report) {
    $psi = [Diagnostics.ProcessStartInfo]::new($powerShell)
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    foreach ($argument in @('-NoProfile','-File',$compareScript,'-BeforePath',$Before,'-AfterPath',$After,'-RulesPath',$Rules,'-ReportPath',$Report)) {
        [void]$psi.ArgumentList.Add($argument)
    }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $psi
    [void]$process.Start()
    $stdout = $process.StandardOutput.ReadToEndAsync()
    $stderr = $process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(15000)) { $process.Kill($true); throw 'Snapshot comparator subprocess timed out.' }
    return [pscustomobject]@{ ExitCode=$process.ExitCode; Stdout=$stdout.Result; Stderr=$stderr.Result }
}

try {
    $before = @{
        captured_at = '2026-01-01T00:00:00Z'; world='NEWWORLD.ZEN'
        player=@{ position=@{x=100.0;y=200.0;z=300.0}; health=90 }
        npcs=@(@{name='XARDAS'; health=100})
        inventory=@(@{instance_id=1001; amount=2})
        daedalus=@{TEST_COUNTER=4}; journal=@(@{title='A quest'; status='running'})
        vobs=@(@{name='CHEST'; position=@{x=1.0;y=2.0;z=3.0}})
        movers=@(@{name='GATE'; state=0}); volatile='before'
    }
    $after = @{
        captured_at = '2026-01-01T00:05:00Z'; world='NEWWORLD.ZEN'
        player=@{ position=@{x=103.0;y=200.0;z=300.0}; health=90 }
        npcs=@(@{name='XARDAS'; health=100})
        inventory=@(@{instance_id=1001; amount=2})
        daedalus=@{TEST_COUNTER=4}; journal=@(@{title='A quest'; status='running'})
        vobs=@(@{name='CHEST'; position=@{x=1.0;y=2.0;z=3.0}})
        movers=@(@{name='GATE'; state=0}); volatile='after'
    }
    $beforePath = Write-TestJson 'before.json' $before
    $afterPath = Write-TestJson 'after.json' $after
    $rulesPath = Write-TestJson 'rules.json' @{
        ignore_paths=@('captured_at','volatile','npcs.*.health')
        tolerances=@{'player.position.x'=5}
        expected_values=@{captured_at='2026-01-01T00:05:00Z'; world='NEWWORLD.ZEN'; 'player.health'=90}
    }
    $reportPath = Join-Path $testRoot 'matched-report.json'
    $matched = Invoke-Comparison $beforePath $afterPath $rulesPath $reportPath
    $matchedReport = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
    if ($matched.ExitCode -ne 0 -or $matchedReport.status -ne 'matched' -or
        $matchedReport.counts.ignored -lt 3 -or $matchedReport.counts.expectations_met -ne 3) {
        throw "Expected tolerance/ignore/expected-value comparison to pass. $($matched.Stderr) $($matched.Stdout)"
    }

    $dateBeforePath = Write-TestJson 'date-before.json' @{ captured_at='2026-01-01T00:00:00Z' }
    $dateAfterPath = Write-TestJson 'date-after.json' @{ captured_at='2026-01-01T00:05:00Z' }
    $dateReportPath = Join-Path $testRoot 'date-report.json'
    $dateComparison = Invoke-Comparison $dateBeforePath $dateAfterPath '' $dateReportPath
    $dateReport = Get-Content -LiteralPath $dateReportPath -Raw | ConvertFrom-Json
    $dateChange = @($dateReport.changes | Where-Object path -eq 'captured_at')
    if ($dateComparison.ExitCode -ne 1 -or $dateReport.status -ne 'differences_found' -or
        $dateChange.Count -ne 1 -or $dateChange[0].status -ne 'difference') {
        throw "Expected ISO timestamps to compare as scalar values without numeric conversion. $($dateComparison.Stderr) $($dateComparison.Stdout)"
    }

    $different = @{
        captured_at='2026-01-01T00:05:00Z'; world='NEWWORLD.ZEN'
        player=@{position=@{x=140.0;y=200.0;z=300.0};health=80}
    }
    $differentPath = Write-TestJson 'different.json' $different
    $differenceReportPath = Join-Path $testRoot 'difference-report.json'
    $difference = Invoke-Comparison $beforePath $differentPath $rulesPath $differenceReportPath
    $differenceReport = Get-Content -LiteralPath $differenceReportPath -Raw | ConvertFrom-Json
    if ($difference.ExitCode -ne 1 -or $differenceReport.status -ne 'differences_found' -or
        $differenceReport.counts.expectation_failures -lt 1) {
        throw "Expected changed state to be reported as a difference. $($difference.Stderr) $($difference.Stdout)"
    }

    $unavailable = @{
        captured_at='2026-01-01T00:05:00Z'; world='NEWWORLD.ZEN'
        player=@{position=@{x=100.0;y=200.0;z=300.0};health=90}
        movers=@{available=$false;reason='no mover data'}
    }
    $unavailablePath = Write-TestJson 'unavailable.json' $unavailable
    $incompleteReportPath = Join-Path $testRoot 'incomplete-report.json'
    $incomplete = Invoke-Comparison $beforePath $unavailablePath $rulesPath $incompleteReportPath
    $incompleteReport = Get-Content -LiteralPath $incompleteReportPath -Raw | ConvertFrom-Json
    if ($incomplete.ExitCode -ne 2 -or $incompleteReport.status -ne 'incomplete' -or
        $incompleteReport.counts.unavailable -lt 1) {
        throw "Expected missing/unavailable fields to produce an incomplete report. $($incomplete.Stderr) $($incomplete.Stdout)"
    }

    'PASS: numeric tolerances, ignored paths, and expected values'
    'PASS: ISO timestamp values compare without numeric conversion'
    'PASS: changed state produces a machine-readable difference report'
    'PASS: unavailable data is distinguished from a mismatch'
} finally {
    $resolvedRoot = [IO.Path]::GetFullPath($testRoot)
    $tempRoot = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolvedRoot.StartsWith($tempRoot, [StringComparison]::OrdinalIgnoreCase) -and
        (Split-Path -Parent $resolvedRoot) -eq $tempRoot.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolvedRoot -Recurse -Force
    } else {
        throw 'Refusing to remove a test directory outside the system temporary directory.'
    }
}
