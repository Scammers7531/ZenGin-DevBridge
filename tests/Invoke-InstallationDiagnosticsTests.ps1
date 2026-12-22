[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$build = [IO.Path]::GetFullPath((Join-Path $root 'build'))
$fixture = [IO.Path]::GetFullPath((Join-Path $build ('health-test-' + [guid]::NewGuid().ToString('N'))))
if (-not $fixture.StartsWith($build + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw 'Invalid fixture path' }
$diagnostic = Join-Path $root 'client/powershell/Test-DevBridgeInstallation.ps1'
try {
    New-Item -ItemType Directory -Force -Path (Join-Path $fixture 'System/Autorun') | Out-Null
    $missing = & $diagnostic -GameRoot $fixture -Probe | ConvertFrom-Json
    if ($missing.ok -or 'SKIPPED' -notin $missing.checks.status) { throw 'Missing installation was not detected.' }
    Set-Content -LiteralPath (Join-Path $fixture 'System/Gothic2.exe') -Value 'fixture'
    Set-Content -LiteralPath (Join-Path $fixture 'System/Autorun/ZenGinDevBridge.dll') -Value 'fixture'
    Set-Content -LiteralPath (Join-Path $fixture 'ZenGinDevBridge.config.json') -Value '{"exchange_directory":"../other"}'
    $invalid = & $diagnostic -GameRoot $fixture | ConvertFrom-Json
    if ($invalid.ok -or -not ($invalid.checks | Where-Object { $_.name -eq 'configuration' -and $_.status -eq 'FAIL' })) {
        throw 'Invalid configuration was not detected.'
    }
    Set-Content -LiteralPath (Join-Path $fixture 'ZenGinDevBridge.config.json') -Value '{"exchange_directory":"ZenGinDevBridge"}'
    $wrongHash = & $diagnostic -GameRoot $fixture -ExpectedDllSha256 ('0' * 64) | ConvertFrom-Json
    if ($wrongHash.ok) { throw 'DLL mismatch was not detected.' }
    Write-Output 'PASS: missing installation, invalid configuration and DLL mismatch.'
} finally {
    if (Test-Path -LiteralPath $fixture) { Remove-Item -LiteralPath $fixture -Recurse -Force }
}
