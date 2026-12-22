[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$ExpectedDllSha256,
    [Parameter(Mandatory)][string]$SourceRevision,
    [string]$DllPath = (Join-Path $PSScriptRoot '../build/g2a-v080/ZenGinDevBridge.dll'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '../build/releases/v0.8.0-candidate')
)

$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$output = [IO.Path]::GetFullPath($OutputDirectory)
$buildRoot = [IO.Path]::GetFullPath((Join-Path $root 'build')) + [IO.Path]::DirectorySeparatorChar
if (-not ($output + [IO.Path]::DirectorySeparatorChar).StartsWith($buildRoot, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Release output must be under the local build directory.'
}
& (Join-Path $PSScriptRoot 'Assert-DevBridgeDiskSpace.ps1') -Path @($output, [IO.Path]::GetTempPath()) -Operation 'release packaging'
if ($SourceRevision -notmatch '^[0-9a-fA-F]{40}$') { throw 'A full source revision is required.' }
& git -C $root cat-file -e "$SourceRevision^{commit}"
if ($LASTEXITCODE -ne 0) { throw 'Source revision was not found.' }
& git -C $root diff --quiet $SourceRevision -- src CMakeLists.txt
if ($LASTEXITCODE -ne 0) { throw 'Source differs from the DLL source revision.' }
$dll = [IO.Path]::GetFullPath($DllPath)
$dllHash = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
if ($dllHash -ne $ExpectedDllSha256.ToUpperInvariant()) { throw 'DLL hash mismatch.' }
$reader = [IO.BinaryReader]::new([IO.File]::OpenRead($dll))
try {
    $reader.BaseStream.Position = 0x3c
    $pe = $reader.ReadInt32()
    $reader.BaseStream.Position = $pe
    if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x14c) { throw 'DLL must be x86 PE.' }
} finally { $reader.Dispose() }

$files = [ordered]@{ 'ZenGinDevBridge.dll' = $dll }
foreach ($relative in @(
    'config/ZenGinDevBridge.config.example.json',
    'client/powershell/DevBridge.TestArtifacts.psm1','client/powershell/Compare-DevBridgeSequenceResults.ps1',
    'client/powershell/Export-DevBridgeReplay.ps1','client/powershell/Invoke-DevBridgeReplay.ps1',
    'docs/ADVANCED-TESTING.md','docs/ADVANCED-TESTING.en.md','docs/V0.8.0-VALIDATION.md','docs/V0.8.0-VALIDATION.en.md',
    'docs/V0.8.0-EXTENDED-VALIDATION.md','docs/V0.8.0-EXTENDED-VALIDATION.en.md',
    'tests/sequences/advanced-observe.json','tests/sequences/advanced-suite.json','tests/sequences/advanced-prepare-objects.json',
    'README.md','README.en.md','CHANGELOG.md','CHANGELOG.en.md','RELEASE-NOTES.md','RELEASE-NOTES.en.md','LICENSE',
    'THIRD_PARTY_NOTICES.md','THIRD_PARTY_NOTICES.en.md','docs/V0.6.5-VALIDATION.md','docs/V0.6.5-VALIDATION.en.md',
    'docs/V0.6.5-EXTENDED-VALIDATION.md','docs/V0.6.5-EXTENDED-VALIDATION.en.md',
    'docs/TESTBED-STATUS.md','docs/TESTBED-STATUS.en.md',
    'docs/V0.5.0-INTEGRATION.md','docs/V0.5.0-INTEGRATION.en.md',
    'docs/V0.5.0-RUNTIME-VALIDATION.md','docs/V0.5.0-RUNTIME-VALIDATION.en.md',
    'docs/V0.5.0-TEST-COVERAGE.md','docs/V0.5.0-TEST-COVERAGE.en.md',
    'docs/V0.5.5-NAVIGATION-VALIDATION.md','docs/V0.5.5-NAVIGATION-VALIDATION.en.md',
    'docs/API.md','docs/API.en.md','docs/TEST-SETUP.md','docs/TEST-SETUP.en.md',
    'docs/ROADMAP.md','docs/ROADMAP.en.md','docs/NAVIGATION.md','docs/NAVIGATION.en.md',
    'docs/SCRIPT-DIAGNOSTICS.md','docs/SCRIPT-DIAGNOSTICS.en.md',
    'docs/V0.6.0-VALIDATION.md' , 'docs/V0.6.0-VALIDATION.en.md',
    'docs/V0.6.0-EXTENDED-VALIDATION.md','docs/V0.6.0-EXTENDED-VALIDATION.en.md',
    'docs/V0.6.0-DIAGNOSTICS-PLAN.md','docs/V0.6.0-DIAGNOSTICS-PLAN.en.md',
    'client/powershell/Query-DevBridge.ps1','client/powershell/Get-DevBridgeRuntimeHealth.ps1','client/powershell/Invoke-DevBridgeStoryDiagnostics.ps1',
    'client/powershell/Invoke-DevBridgeTestProfile.ps1','client/powershell/Invoke-DevBridgeTestSequence.ps1',
    'client/powershell/Invoke-DevBridgeTestSuite.ps1','docs/AUTOMATED-TESTING.md','docs/AUTOMATED-TESTING.en.md',
    'tests/sequences/automated-player-setup.json','tests/sequences/automated-readonly.json','tests/sequences/automated-suite.json','tests/sequences/automated-story-observe.json',
    'client/powershell/Invoke-DevBridgeRoute.ps1','client/powershell/Watch-DevBridgeSession.ps1',
    'scripts/Assert-DevBridgeDiskSpace.ps1','tests/profiles/test-setup-profiles.json',
    'docs/VISUAL-AUDIO-DIAGNOSTICS.md','docs/VISUAL-AUDIO-DIAGNOSTICS.en.md',
    'docs/V0.7.0-VALIDATION.md','docs/V0.7.0-VALIDATION.en.md',
    'docs/V0.7.0-EXTENDED-VALIDATION.md','docs/V0.7.0-EXTENDED-VALIDATION.en.md',
    'tests/sequences/visual-audio-readonly.json','tests/sequences/visual-audio-suite.json',
    'tests/sequences/visual-audio-observe.json','tests/sequences/visual-audio-observe-suite.json',
    'tests/sequences/visual-audio-negative.json'
)) { $files[$relative] = Join-Path $root $relative }
foreach ($license in Get-ChildItem -LiteralPath (Join-Path $root 'LICENSES') -File | Sort-Object Name) {
    $files['LICENSES/' + $license.Name] = $license.FullName
}
foreach ($file in $files.Values) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing candidate file: $file" }
}
$zip = Join-Path $output 'ZenGinDevBridge-0.8.0-win32.zip'
$sums = Join-Path $output 'SHA256SUMS-v0.8.0.txt'
if ((Test-Path -LiteralPath $zip) -or (Test-Path -LiteralPath $sums)) { throw 'Candidate output already exists.' }
$hashes = [ordered]@{}
foreach ($entry in $files.GetEnumerator()) { $hashes[$entry.Key] = (Get-FileHash -LiteralPath $entry.Value -Algorithm SHA256).Hash }
$manifest = [ordered]@{ version='0.8.0'; protocol_version=1; architecture='x86'; api_commands=85
    source_revision=$SourceRevision; dll_sha256=$dllHash; files=$hashes } | ConvertTo-Json -Depth 8
[void][IO.Directory]::CreateDirectory($output)
Add-Type -AssemblyName System.IO.Compression.FileSystem
$stream = [IO.File]::Open($zip, [IO.FileMode]::CreateNew)
try {
    $archive = [IO.Compression.ZipArchive]::new($stream, [IO.Compression.ZipArchiveMode]::Create, $true)
    try {
        foreach ($entry in $files.GetEnumerator()) {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $entry.Value, $entry.Key, [IO.Compression.CompressionLevel]::Optimal)
        }
        $writer = [IO.StreamWriter]::new($archive.CreateEntry('manifest.json').Open(), [Text.UTF8Encoding]::new($false))
        try { $writer.Write($manifest) } finally { $writer.Dispose() }
    } finally { $archive.Dispose() }
} finally { $stream.Dispose() }
$archive = [IO.Compression.ZipFile]::OpenRead($zip)
try {
    if ($archive.Entries.Count -ne ($files.Count + 1)) { throw 'Archive entry count mismatch.' }
    foreach ($entry in $files.GetEnumerator()) {
        $item = $archive.GetEntry($entry.Key)
        if (-not $item) { throw "Missing archive entry: $($entry.Key)" }
        $input = $item.Open()
        try { $actual = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($input)) }
        finally { $input.Dispose() }
        if ($actual -ne $hashes[$entry.Key]) { throw "Archive mismatch: $($entry.Key)" }
    }
    $reader = [IO.StreamReader]::new($archive.GetEntry('manifest.json').Open())
    try { if ($reader.ReadToEnd() -ne $manifest) { throw 'Manifest mismatch.' } } finally { $reader.Dispose() }
} finally { $archive.Dispose() }
$zipHash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
$sumStream = [IO.File]::Open($sums, [IO.FileMode]::CreateNew)
try {
    $bytes = [Text.UTF8Encoding]::new($false).GetBytes("$zipHash  $([IO.Path]::GetFileName($zip))`r`n$dllHash  ZenGinDevBridge.dll`r`n")
    $sumStream.Write($bytes, 0, $bytes.Length)
} finally { $sumStream.Dispose() }
[pscustomobject]@{zip=$zip;zip_sha256=$zipHash;dll_sha256=$dllHash;file_count=($files.Count+1)} | ConvertTo-Json -Compress
