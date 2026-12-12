[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$DllPath,
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\build\dev-package'),
    [string]$PluginVersion,
    [string]$CommitSha,
    [string]$Branch,
    [string]$WorkflowRunId,
    [string]$CompilerVersion,
    [string]$TestSummary = 'not recorded',
    [switch]$SourceArchive
)
# Builds the DEVELOPMENT candidate package (not the official release package; scripts/package.ps1 stays for v0.4.0).
# The package holds the DLL, config samples, clients, tools, runtime scenarios, validation runner, PL/EN docs, schemas,
# licences, a MANIFEST.json and SHA256SUMS.txt. It contains no Gothic files and no private data.
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$DllPath = [IO.Path]::GetFullPath($DllPath)
$OutputDirectory = [IO.Path]::GetFullPath($OutputDirectory)
if (-not (Test-Path -LiteralPath $DllPath -PathType Leaf)) { throw "DLL not found: $DllPath" }
if (-not $PluginVersion) {
    $cmake = Get-Content -LiteralPath (Join-Path $repoRoot 'CMakeLists.txt') -Raw
    if ($cmake -match 'DEVBRIDGE_VERSION_STRING\s+"([^"]+)"') { $PluginVersion = $Matches[1] } else { throw 'Plugin version not found in CMakeLists.txt; pass -PluginVersion.' }
}
if (-not $CommitSha) { try { $CommitSha = (git -C $repoRoot rev-parse HEAD).Trim() } catch { $CommitSha = 'unknown' } }
if (-not $Branch) { try { $Branch = (git -C $repoRoot rev-parse --abbrev-ref HEAD).Trim() } catch { $Branch = 'unknown' } }

function Get-Sha256([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant() }

$include = [Collections.Generic.List[object]]::new()
function Add-File([string]$Source, [string]$Entry) { $include.Add([pscustomobject]@{ source = $Source; entry = $Entry }) }
function Add-Tree([string]$RelativeDir, [string[]]$Patterns, [switch]$Recurse) {
    $dir = Join-Path $repoRoot $RelativeDir
    if (-not (Test-Path -LiteralPath $dir -PathType Container)) { throw "Package directory missing: $RelativeDir" }
    foreach ($pattern in $Patterns) {
        $files = if ($Recurse) { Get-ChildItem -LiteralPath $dir -Filter $pattern -File -Recurse } else { Get-ChildItem -LiteralPath $dir -Filter $pattern -File }
        foreach ($file in ($files | Sort-Object FullName)) {
            $relative = $file.FullName.Substring($repoRoot.Length).TrimStart('\','/').Replace('\','/')
            Add-File $file.FullName $relative
        }
    }
}
Add-File $DllPath 'ZenGinDevBridge.dll'
foreach ($name in @('README.md','README.en.md','CHANGELOG.md','CHANGELOG.en.md','RELEASE-NOTES.md','RELEASE-NOTES.en.md','LICENSE','THIRD_PARTY_NOTICES.md','THIRD_PARTY_NOTICES.en.md','AGENTS.md')) { Add-File (Join-Path $repoRoot $name) $name }
Add-Tree 'LICENSES' @('*') -Recurse
Add-Tree 'config-samples' @('*.json')
Add-Tree 'client/powershell' @('*.ps1')
Add-Tree 'docs' @('*.md','*.json')
Add-Tree 'docs/schemas' @('*.json')
Add-Tree 'tests' @('*.ps1')
Add-Tree 'tests/sequences' @('*.json')
Add-Tree 'tests/runtime' @('*.json') -Recurse
Add-Tree 'tests/cloud' @('*.py','*.sh')
Add-Tree 'tools' @('*.py')
Add-Tree 'scripts' @('*.ps1')
$duplicates = @($include | Group-Object entry | Where-Object Count -gt 1)
if ($duplicates.Count) { throw "Duplicate package entries: $($duplicates.Name -join ', ')" }

$commandCatalog = Get-Content -LiteralPath (Join-Path $repoRoot 'docs/api-commands.json') -Raw | ConvertFrom-Json
$runtimeCatalog = Get-Content -LiteralPath (Join-Path $repoRoot 'tests/runtime/catalog.json') -Raw | ConvertFrom-Json
$dependencies = @()
try {
    foreach ($line in (git -C $repoRoot submodule status 2>$null)) {
        if ($line -match '^[\s\+\-U]*([0-9a-f]{40})\s+(\S+)') { $dependencies += [ordered]@{ path = $Matches[2]; commit = $Matches[1] } }
    }
} catch {}

$stagingRoot = Join-Path $OutputDirectory ('staging-' + [Guid]::NewGuid().ToString('N'))
$packageBase = "ZenGinDevBridge-dev-$PluginVersion-win32"
[void][IO.Directory]::CreateDirectory($stagingRoot)
try {
    $root = Join-Path $stagingRoot $packageBase
    [void][IO.Directory]::CreateDirectory($root)
    $files = [Collections.Generic.List[object]]::new()
    foreach ($item in $include) {
        $destination = Join-Path $root ($item.entry -replace '/', [IO.Path]::DirectorySeparatorChar)
        $parent = Split-Path -Parent $destination
        if (-not (Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
        Copy-Item -LiteralPath $item.source -Destination $destination -Force
        $files.Add([ordered]@{ path = $item.entry; bytes = (Get-Item -LiteralPath $destination).Length; sha256 = Get-Sha256 $destination })
    }
    $manifest = [ordered]@{
        manifest_version = 1
        package = $packageBase
        kind = 'development candidate (not an official release)'
        plugin_version = $PluginVersion
        protocol_version = 1
        source_commit = $CommitSha
        source_branch = $Branch
        workflow_run_id = $WorkflowRunId
        build_utc = [DateTime]::UtcNow.ToString('o')
        build_configuration = 'Release'
        compiler = $CompilerVersion
        architecture = 'x86 (Gothic II NotR)'
        dll_sha256 = Get-Sha256 $DllPath
        api_command_count = @($commandCatalog.commands).Count
        runtime_scenarios = @($runtimeCatalog.scenarios).Count
        pinned_dependencies = $dependencies
        automated_tests = $TestSummary
        runtime_verification = 'NOT RUN: no Gothic II was available; every in-game behaviour is unverified until docs/LOCAL-VALIDATION-PLAN is executed'
        files = $files.ToArray()
    }
    $manifestText = ConvertTo-Json -InputObject $manifest -Depth 20
    [IO.File]::WriteAllText((Join-Path $root 'MANIFEST.json'), $manifestText, [Text.UTF8Encoding]::new($false))
    $sums = [Collections.Generic.List[string]]::new()
    foreach ($file in (Get-ChildItem -LiteralPath $root -File -Recurse | Sort-Object FullName)) {
        $relative = $file.FullName.Substring($root.Length).TrimStart('\','/').Replace('\','/')
        if ($relative -eq 'SHA256SUMS.txt') { continue }
        $sums.Add(('{0}  {1}' -f (Get-Sha256 $file.FullName), $relative))
    }
    [IO.File]::WriteAllText((Join-Path $root 'SHA256SUMS.txt'), (($sums -join "`n") + "`n"), [Text.UTF8Encoding]::new($false))

    [void][IO.Directory]::CreateDirectory($OutputDirectory)
    $zipPath = Join-Path $OutputDirectory "$packageBase.zip"
    if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::CreateFromDirectory($root, $zipPath, [IO.Compression.CompressionLevel]::Optimal, $true)
    $zipHash = Get-Sha256 $zipPath
    [IO.File]::WriteAllText((Join-Path $OutputDirectory "$packageBase.zip.sha256"), "$zipHash  $packageBase.zip`n", [Text.UTF8Encoding]::new($false))
    Write-Host "Package: $zipPath"
    Write-Host "Package SHA-256 $zipHash"
    Write-Host "DLL SHA-256 $($manifest.dll_sha256)"

    if ($SourceArchive) {
        $sourcePath = Join-Path $OutputDirectory "ZenGinDevBridge-source-$($CommitSha.Substring(0, [Math]::Min(12, $CommitSha.Length))).zip"
        git -C $repoRoot archive --format=zip --prefix="ZenGinDevBridge-source/" -o $sourcePath HEAD
        if ($LASTEXITCODE -ne 0) { throw 'git archive failed' }
        [IO.File]::WriteAllText("$sourcePath.sha256", ("$(Get-Sha256 $sourcePath)  $([IO.Path]::GetFileName($sourcePath))`n"), [Text.UTF8Encoding]::new($false))
        Write-Host "Source archive: $sourcePath (submodules are NOT included; see MANIFEST.json pinned_dependencies)"
    }
} finally {
    $resolved = [IO.Path]::GetFullPath($stagingRoot)
    if ($resolved.StartsWith($OutputDirectory, [StringComparison]::OrdinalIgnoreCase) -and $resolved -ne $OutputDirectory) { Remove-Item -LiteralPath $resolved -Recurse -Force }
}
