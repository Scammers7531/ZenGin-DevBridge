[CmdletBinding()]
param(
    [string]$DllPath = (Join-Path $PSScriptRoot '..\build\_local-v0.4.5\candidates\ZenGinDevBridge-0.4.5-post-dodge-delay-FC889DF9.dll'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\release'),
    [string]$ExpectedDllSha256 = 'FC889DF90B0ADA0A8315AD0110D08CB48B45D33A9062273396E742A68535CD1D',
    [switch]$Force
)

$ErrorActionPreference='Stop'
$repoRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$DllPath=[IO.Path]::GetFullPath($DllPath)
$OutputDirectory=[IO.Path]::GetFullPath($OutputDirectory)
if (-not $OutputDirectory.StartsWith($repoRoot,[StringComparison]::OrdinalIgnoreCase)) {
    throw "OutputDirectory must stay inside the repository: $OutputDirectory"
}
if (-not (Test-Path -LiteralPath $DllPath -PathType Leaf)) { throw "Candidate DLL not found: $DllPath" }
$dllHash=(Get-FileHash -LiteralPath $DllPath -Algorithm SHA256).Hash
if ($dllHash -ne $ExpectedDllSha256.ToUpperInvariant()) { throw "Candidate DLL SHA-256 mismatch: $dllHash" }

$packageName='ZenGinDevBridge-0.4.5-win32.zip'
$checksumName='SHA256SUMS-v0.4.5.txt'
$zipPath=Join-Path $OutputDirectory $packageName
$checksumPath=Join-Path $OutputDirectory $checksumName
if ((Test-Path -LiteralPath $zipPath) -or (Test-Path -LiteralPath $checksumPath)) {
    if (-not $Force) { throw 'Candidate package or checksum already exists; use -Force only to replace these named local candidate artifacts.' }
    foreach($path in @($zipPath,$checksumPath)) {
        if (Test-Path -LiteralPath $path) {
            $resolved=[IO.Path]::GetFullPath($path)
            if (-not $resolved.StartsWith($OutputDirectory,[StringComparison]::OrdinalIgnoreCase)) { throw "Refusing to overwrite path outside OutputDirectory: $resolved" }
        }
    }
}

$manifest=[Collections.Generic.List[object]]::new()
$manifest.Add([pscustomobject]@{source=$DllPath;entry='ZenGinDevBridge.dll'})
foreach($relative in @(
    'README.md','README.en.md','CHANGELOG.md','CHANGELOG.en.md','RELEASE-NOTES.md','RELEASE-NOTES.en.md',
    'docs/API.md','docs/API.en.md','docs/TESTBED-STATUS.md','docs/TESTBED-STATUS.en.md','docs/ROADMAP.md','docs/ROADMAP.en.md',
    'LICENSE','THIRD_PARTY_NOTICES.md','THIRD_PARTY_NOTICES.en.md',
    'client/powershell/Query-DevBridge.ps1','client/powershell/Invoke-DevBridgeTestSequence.ps1',
    'client/powershell/Invoke-DevBridgeRoute.ps1','client/powershell/Watch-DevBridgeSession.ps1',
    'scripts/Assert-DevBridgeDiskSpace.ps1',
    'tests/New-DevBridgeStateSnapshot.ps1','tests/Compare-DevBridgeSnapshots.ps1',
    'tests/Invoke-ClientLockTests.ps1','tests/Invoke-PlayerControlTests.ps1',
    'tests/Invoke-RuntimeSmokeTests.ps1','tests/Invoke-SnapshotComparisonTests.ps1',
    'tests/sequences/combat-smoke-template.json','tests/sequences/diagnostic-smoke.json',
    'tests/sequences/combat-cancel.pl.json','tests/sequences/combat-cancel.en.json',
    'tests/sequences/combat-smoke.pl.json','tests/sequences/combat-smoke.en.json',
    'tests/sequences/equipment-change.pl.json','tests/sequences/equipment-change.en.json',
    'tests/sequences/dialogue-inspection.json','tests/sequences/world-interaction-and-save.json'
)) { $manifest.Add([pscustomobject]@{source=(Join-Path $repoRoot $relative);entry=$relative}) }
foreach($license in @(Get-ChildItem -LiteralPath (Join-Path $repoRoot 'LICENSES') -File | Sort-Object Name)) {
    $manifest.Add([pscustomobject]@{source=$license.FullName;entry=('LICENSES/'+$license.Name)})
}
foreach($item in $manifest) {
    if (-not (Test-Path -LiteralPath $item.source -PathType Leaf)) { throw "Required package file is missing: $($item.source)" }
}
$duplicateEntries=@($manifest | Group-Object entry | Where-Object Count -gt 1)
if ($duplicateEntries.Count) { throw "Duplicate package entries: $($duplicateEntries.Name -join ', ')" }

[void][IO.Directory]::CreateDirectory($OutputDirectory)
$staging=Join-Path (Join-Path $repoRoot 'build') ('package-v0.4.5-'+[Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($staging)
$createdZip=$false
try {
    foreach($item in $manifest) {
        $destination=Join-Path $staging ($item.entry -replace '/', '\')
        $parent=Split-Path -Parent $destination
        if ($parent -and -not(Test-Path -LiteralPath $parent -PathType Container)) { [void][IO.Directory]::CreateDirectory($parent) }
        Copy-Item -LiteralPath $item.source -Destination $destination -Force
    }
    if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::CreateFromDirectory($staging,$zipPath,[IO.Compression.CompressionLevel]::Optimal,$false)
    $createdZip=$true
    $zipHash=(Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash
    $checksumText="$zipHash  $packageName`r`n$dllHash  ZenGinDevBridge.dll`r`n"
    [IO.File]::WriteAllText($checksumPath,$checksumText,[Text.UTF8Encoding]::new($false))
    $archive=[IO.Compression.ZipFile]::OpenRead($zipPath)
    try {
        $entries=@($archive.Entries)
        if ($entries.Count -ne $manifest.Count) { throw "ZIP entry count mismatch: expected $($manifest.Count), found $($entries.Count)" }
        foreach($item in $manifest) {
            $entryName=$item.entry -replace '\\','/'
            $zipEntry=$archive.GetEntry($entryName)
            if ($null -eq $zipEntry) { throw "ZIP is missing required entry: $entryName" }
            $stream=$zipEntry.Open()
            try {
                $memory=[IO.MemoryStream]::new()
                try { $stream.CopyTo($memory); $entryHash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($memory.ToArray())) }
                finally { $memory.Dispose() }
            } finally { $stream.Dispose() }
            $sourceHash=(Get-FileHash -LiteralPath $item.source -Algorithm SHA256).Hash
            if ($entryHash -ne $sourceHash) { throw "ZIP content mismatch for $entryName" }
        }
    } finally { $archive.Dispose() }
    [pscustomobject]@{package=$zipPath;package_sha256=$zipHash;dll_sha256=$dllHash;file_count=$manifest.Count;checksum_file=$checksumPath} | ConvertTo-Json -Compress
} catch {
    if ($createdZip -and (Test-Path -LiteralPath $zipPath)) { Remove-Item -LiteralPath $zipPath -Force }
    if (Test-Path -LiteralPath $checksumPath) { Remove-Item -LiteralPath $checksumPath -Force }
    throw
} finally {
    if (Test-Path -LiteralPath $staging -PathType Container) {
        $resolved=[IO.Path]::GetFullPath($staging)
        if (-not $resolved.StartsWith((Join-Path $repoRoot 'build'),[StringComparison]::OrdinalIgnoreCase)) { throw "Refusing to remove unexpected staging path: $resolved" }
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
