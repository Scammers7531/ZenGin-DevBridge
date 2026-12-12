[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$script = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot 'Compare-DevBridgeSequenceResults.ps1'))
$powerShell = (Get-Command pwsh -ErrorAction Stop).Source
$root = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-seqcmp-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$failures = 0
function Write-Result([string]$Name, [string]$Status, $Steps) {
    $path = Join-Path $root $Name
    [IO.File]::WriteAllText($path, ([ordered]@{ sequence = 'x'; status = $Status; steps = $Steps } | ConvertTo-Json -Depth 6), [Text.UTF8Encoding]::new($false))
    return $path
}
function Step($Id, $Status, $Ms = 10) { [ordered]@{ id = $Id; command = 'ping'; status = $Status; reason = ''; duration_ms = $Ms } }
function Run([string[]]$Arguments) {
    $output = & $powerShell -NoProfile -File $script @Arguments 2>&1
    return [pscustomobject]@{ Code = $LASTEXITCODE; Text = ($output -join "`n") }
}
function Check([bool]$Ok, [string]$Name) {
    if ($Ok) { Write-Host "PASS: $Name" } else { Write-Host "FAIL: $Name"; $script:failures++ }
}
try {
    $a = Write-Result 'a.json' 'PASS' @((Step 's1' 'PASS'), (Step 's2' 'PASS'), (Step 's3' 'FAIL'), (Step 'gone' 'PASS'))
    $b = Write-Result 'b.json' 'FAIL' @((Step 's1' 'PASS'), (Step 's2' 'FAIL'), (Step 's3' 'PASS'), (Step 'new' 'PASS'))
    $r = Run @('-BeforePath', $a, '-AfterPath', $b)
    $report = $r.Text | ConvertFrom-Json
    Check ($r.Code -eq 1) 'a regression yields exit code 1'
    Check ($report.regressions.Count -eq 1 -and $report.regressions[0].id -eq 's2') 'PASS to FAIL is a regression'
    Check ($report.fixes.Count -eq 1 -and $report.fixes[0].id -eq 's3') 'FAIL to PASS is a fix'
    Check ($report.added_steps -contains 'new' -and $report.removed_steps -contains 'gone') 'added and removed steps are listed'
    $r = Run @('-BeforePath', $a, '-AfterPath', $a)
    Check ($r.Code -eq 0 -and ($r.Text | ConvertFrom-Json).regression_count -eq 0) 'identical results have no regression'
    $slow = Write-Result 'slow.json' 'PASS' @((Step 's1' 'PASS' 500), (Step 's2' 'PASS'), (Step 's3' 'FAIL'), (Step 'gone' 'PASS'))
    $r = Run @('-BeforePath', $a, '-AfterPath', $slow, '-DurationToleranceMs', '100')
    Check ($r.Code -eq 0 -and ($r.Text | ConvertFrom-Json).slower_steps.Count -eq 1) 'slower steps are reported without failing'
    $unavail = Write-Result 'u.json' 'UNAVAILABLE' @((Step 's1' 'UNAVAILABLE'), (Step 's2' 'PASS'), (Step 's3' 'FAIL'), (Step 'gone' 'PASS'))
    $r = Run @('-BeforePath', $a, '-AfterPath', $unavail)
    Check ($r.Code -eq 1) 'PASS to UNAVAILABLE counts as a regression'
    $bad = Join-Path $root 'bad.json'; [IO.File]::WriteAllText($bad, '{"nope":1}')
    $r = Run @('-BeforePath', $a, '-AfterPath', $bad)
    Check ($r.Code -ne 0 -and $r.Text -match 'not a sequence result') 'non-result files are rejected'
    $dup = Write-Result 'd.json' 'PASS' @((Step 's1' 'PASS'), (Step 's1' 'PASS'))
    $r = Run @('-BeforePath', $a, '-AfterPath', $dup)
    Check ($r.Code -ne 0 -and $r.Text -match 'duplicate') 'duplicate step ids are rejected'
    $r = Run @('-BeforePath', (Join-Path $root 'missing.json'), '-AfterPath', $a)
    Check ($r.Code -ne 0 -and $r.Text -match 'not found') 'missing files are rejected'
    $rep = Join-Path $root 'out\report.json'
    $null = Run @('-BeforePath', $a, '-AfterPath', $b, '-ReportPath', $rep)
    Check (Test-Path -LiteralPath $rep) 'report file is written'
} finally {
    $full = [IO.Path]::GetFullPath($root)
    if ($full.StartsWith([IO.Path]::GetFullPath([IO.Path]::GetTempPath()), [StringComparison]::OrdinalIgnoreCase) -and $full -match 'ZenGinDevBridge-seqcmp-') {
        Remove-Item -LiteralPath $full -Recurse -Force
    }
}
if ($failures -gt 0) { Write-Host "$failures check(s) failed"; exit 1 }
Write-Host 'All sequence comparison checks passed'
