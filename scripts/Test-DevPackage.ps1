[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$PackagePath,
    [switch]$CheckDllBytes   # Windows build only: PE machine is x86 and the DLL embeds the manifest plugin_version
)
# Verifies a development package: required files, manifest and checksums, forbidden content, JSON/PowerShell validity,
# version consistency. Works on the zip as produced by New-DevPackage.ps1; changes nothing outside a temp folder.
$ErrorActionPreference = 'Stop'
$PackagePath = [IO.Path]::GetFullPath($PackagePath)
if (-not (Test-Path -LiteralPath $PackagePath -PathType Leaf)) { throw "Package not found: $PackagePath" }
$work = Join-Path ([IO.Path]::GetTempPath()) ('devbridge-package-check-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($work)
$problems = [Collections.Generic.List[string]]::new()
function Problem([string]$Text) { $script:problems.Add($Text); Write-Host "PROBLEM: $Text" }
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::ExtractToDirectory($PackagePath, $work)
    $roots = @(Get-ChildItem -LiteralPath $work -Directory)
    if ($roots.Count -ne 1) { throw 'The package must contain exactly one top-level folder.' }
    $root = $roots[0].FullName
    $manifestPath = Join-Path $root 'MANIFEST.json'
    if (-not (Test-Path -LiteralPath $manifestPath)) { throw 'MANIFEST.json is missing.' }
    $manifest = Get-Content -LiteralPath $manifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
    $required = @('ZenGinDevBridge.dll','SHA256SUMS.txt','MANIFEST.json','LICENSE','THIRD_PARTY_NOTICES.md','THIRD_PARTY_NOTICES.en.md','README.md','README.en.md','CHANGELOG.md','CHANGELOG.en.md',
        'client/powershell/Query-DevBridge.ps1','client/powershell/Invoke-DevBridgeTestSequence.ps1','client/powershell/Invoke-DevBridgeLocalValidation.ps1',
        'config-samples/ZenGinDevBridge.config.safe.json','config-samples/ZenGinDevBridge.config.validation-testbed.json',
        'docs/API.md','docs/API.en.md','docs/api-commands.json','docs/api-command-params.json','docs/LOCAL-AGENT-GUIDE.md','docs/LOCAL-AGENT-GUIDE.en.md',
        'tests/runtime/catalog.json','scripts/Update-DevTestbed.ps1','scripts/Restore-DevTestbed.ps1')
    foreach ($path in $required) { if (-not (Test-Path -LiteralPath (Join-Path $root $path) -PathType Leaf)) { Problem "required file missing: $path" } }

    # manifest vs files
    $listed = @{}
    foreach ($entry in $manifest.files) {
        $listed[[string]$entry.path] = $true
        $file = Join-Path $root ([string]$entry.path)
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { Problem "manifest lists a missing file: $($entry.path)"; continue }
        if ((Get-Item -LiteralPath $file).Length -ne [long]$entry.bytes) { Problem "size differs from the manifest: $($entry.path)" }
        if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne ([string]$entry.sha256).ToUpperInvariant()) { Problem "SHA-256 differs from the manifest: $($entry.path)" }
    }
    foreach ($file in (Get-ChildItem -LiteralPath $root -File -Recurse)) {
        $relative = $file.FullName.Substring($root.Length).TrimStart('\','/').Replace('\','/')
        if ($relative -in @('MANIFEST.json','SHA256SUMS.txt')) { continue }
        if (-not $listed.ContainsKey($relative)) { Problem "file not listed in the manifest: $relative" }
    }
    # SHA256SUMS
    foreach ($line in (Get-Content -LiteralPath (Join-Path $root 'SHA256SUMS.txt'))) {
        if (-not $line.Trim()) { continue }
        if ($line -notmatch '^([0-9A-F]{64})  (.+)$') { Problem "bad SHA256SUMS line: $line"; continue }
        $file = Join-Path $root $Matches[2]
        if (-not (Test-Path -LiteralPath $file) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $Matches[1]) { Problem "SHA256SUMS mismatch: $($Matches[2])" }
    }
    # forbidden content
    $forbiddenNames = '\.(tmp|log|sav|vdf|zen|tga|mds|msb|mrm|mdl|pdb|ilk|obj|exe|bak)$|(^|/)(build|\.git|ZenGinDevBridge)/|response\.json$|request\.json$|client\.lock$|diagnostics\.jsonl$'
    foreach ($entry in $manifest.files) {
        if (([string]$entry.path) -match $forbiddenNames) { Problem "forbidden file in the package: $($entry.path)" }
    }
    $textExtensions = '\.(md|json|ps1|py|sh|txt)$'
    foreach ($entry in $manifest.files) {
        if (([string]$entry.path) -notmatch $textExtensions) { continue }
        $text = Get-Content -LiteralPath (Join-Path $root ([string]$entry.path)) -Raw -Encoding UTF8
        if ($text -match '(?i)C:\\Users\\|/home/[a-z0-9_-]+/|BEGIN (RSA |OPENSSH )?PRIVATE KEY|ghp_[A-Za-z0-9]{20,}') { Problem "private-looking content in $($entry.path)" }
    }
    # JSON validity
    foreach ($entry in $manifest.files) {
        if (([string]$entry.path) -like '*.json') {
            try { [void](Get-Content -LiteralPath (Join-Path $root ([string]$entry.path)) -Raw -Encoding UTF8 | ConvertFrom-Json) } catch { Problem "invalid JSON: $($entry.path)" }
        }
    }
    # PowerShell syntax
    foreach ($entry in $manifest.files) {
        if (([string]$entry.path) -like '*.ps1') {
            $errors = $null; $tokens = $null
            [void][Management.Automation.Language.Parser]::ParseFile((Join-Path $root ([string]$entry.path)), [ref]$tokens, [ref]$errors)
            if ($errors -and $errors.Count -gt 0) { Problem "PowerShell syntax error in $($entry.path): $($errors[0].Message)" }
        }
    }
    # version / catalog consistency
    $catalog = Get-Content -LiteralPath (Join-Path $root 'docs/api-commands.json') -Raw | ConvertFrom-Json
    if (@($catalog.commands).Count -ne [int]$manifest.api_command_count) { Problem 'api_command_count in the manifest differs from docs/api-commands.json' }
    $runtime = Get-Content -LiteralPath (Join-Path $root 'tests/runtime/catalog.json') -Raw | ConvertFrom-Json
    if (@($runtime.scenarios).Count -ne [int]$manifest.runtime_scenarios) { Problem 'runtime_scenarios in the manifest differs from the catalog' }
    if ($manifest.runtime_verification -notmatch '^NOT RUN') { Problem 'runtime_verification must state NOT RUN until the local plan is executed' }
    if ([string]$manifest.dll_sha256 -ne (Get-FileHash -LiteralPath (Join-Path $root 'ZenGinDevBridge.dll') -Algorithm SHA256).Hash) { Problem 'dll_sha256 in the manifest differs from the DLL' }
    foreach ($sample in @('safe','validation-testbed')) {
        $config = Get-Content -LiteralPath (Join-Path $root "config-samples/ZenGinDevBridge.config.$sample.json") -Raw | ConvertFrom-Json
        if ($sample -eq 'safe' -and (@($config.PSObject.Properties | Where-Object { $_.Name -like 'allow_*' -and $_.Value -eq $true }).Count -ne 0)) { Problem 'the safe config sample enables a permission' }
    }
    if ($CheckDllBytes) {
        $bytes = [IO.File]::ReadAllBytes((Join-Path $root 'ZenGinDevBridge.dll'))
        $peOffset = [BitConverter]::ToInt32($bytes, 0x3C)
        $machine = [BitConverter]::ToUInt16($bytes, $peOffset + 4)
        if ($machine -ne 0x14C) { Problem ("DLL is not x86 (machine 0x{0:X})" -f $machine) }
        $needle = [Text.Encoding]::ASCII.GetBytes([string]$manifest.plugin_version)
        $found = $false
        for ($i = 0; $i -le $bytes.Length - $needle.Length -and -not $found; $i++) {
            if ($bytes[$i] -ne $needle[0]) { continue }
            $match = $true
            for ($j = 1; $j -lt $needle.Length; $j++) { if ($bytes[$i + $j] -ne $needle[$j]) { $match = $false; break } }
            if ($match) { $found = $true }
        }
        if (-not $found) { Problem 'the DLL does not embed the manifest plugin_version string' }
    }
} finally {
    $resolved = [IO.Path]::GetFullPath($work); $tempParent = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolved.StartsWith($tempParent, [StringComparison]::OrdinalIgnoreCase) -and $resolved -ne $tempParent.TrimEnd([IO.Path]::DirectorySeparatorChar)) { Remove-Item -LiteralPath $resolved -Recurse -Force }
}
if ($problems.Count -gt 0) { Write-Host "Package verification FAILED with $($problems.Count) problem(s)."; exit 1 }
Write-Host 'Package verification passed.'
exit 0
