# Parses every PowerShell script in client/ and tests/ and fails on syntax errors. No game needed.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$failures = 0
$checked = 0
foreach ($file in Get-ChildItem -LiteralPath (Join-Path $root 'client'), (Join-Path $root 'tests') -Filter *.ps1 -Recurse) {
    $tokens = $null; $errors = $null
    [void][Management.Automation.Language.Parser]::ParseFile($file.FullName, [ref]$tokens, [ref]$errors)
    $checked++
    if ($errors -and $errors.Count -gt 0) {
        $failures++
        Write-Host "FAIL: $($file.Name): $($errors[0].Message) (line $($errors[0].Extent.StartLineNumber))"
    }
}
if ($checked -lt 5) { Write-Host 'FAIL: found fewer than 5 scripts'; $failures++ }
if ($failures -gt 0) { Write-Host "Syntax tests failed: $failures"; exit 1 }
Write-Host "Syntax tests passed: $checked scripts parsed"
