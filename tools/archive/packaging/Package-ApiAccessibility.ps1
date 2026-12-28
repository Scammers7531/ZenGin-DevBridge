[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$BaseZip,
    [Parameter(Mandatory)][string]$OutputZip
)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$releaseRoot = [IO.Path]::GetFullPath((Join-Path $root 'build/releases'))
$output = [IO.Path]::GetFullPath($OutputZip)
if (-not $output.StartsWith($releaseRoot + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Output must be inside build/releases.'
}
if (Test-Path -LiteralPath $output) { throw 'Output already exists.' }
$sumPath = Join-Path (Split-Path -Parent $output) 'SHA256SUMS-v0.8.5.txt'
if (Test-Path -LiteralPath $sumPath) { throw 'Checksum output already exists.' }
if ((Get-FileHash -LiteralPath $BaseZip -Algorithm SHA256).Hash -ne '64670DFF66A58EBA34F0E297B6E5FEABF744A74A93175DAABBCF23965241B4DC') {
    throw 'Unexpected v0.8.0 base archive.'
}
$revision = (& git -C $root rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) { throw 'Cannot determine source revision.' }
$changes = @(& git -C $root status --porcelain)
if ($LASTEXITCODE -ne 0 -or $changes.Count) { throw 'Commit source changes before packaging.' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
function Hash-Bytes([byte[]]$Bytes) {
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($Bytes))
}
function Read-Entry($Entry) {
    $stream = $Entry.Open()
    $memory = [IO.MemoryStream]::new()
    try { $stream.CopyTo($memory); return ,$memory.ToArray() }
    finally { $memory.Dispose(); $stream.Dispose() }
}
function Write-Entry($Archive,[string]$Name,[byte[]]$Bytes) {
    $entry = $Archive.CreateEntry($Name,[IO.Compression.CompressionLevel]::Optimal)
    $entry.LastWriteTime = [DateTimeOffset]::new(2026,1,1,0,0,0,[TimeSpan]::Zero)
    $stream = $entry.Open()
    try { $stream.Write($Bytes,0,$Bytes.Length) } finally { $stream.Dispose() }
}
$extra = @(
    'client/examples/devbridge_read.py','client/examples/ping-request.json','client/powershell/Test-DevBridgeInstallation.ps1',
    'docs/API-ACCESSIBILITY.md','docs/API-ACCESSIBILITY.en.md','docs/api-commands.json',
    'docs/schemas/request.schema.json','docs/schemas/response.schema.json',
    'docs/V0.8.5-VALIDATION.md','docs/V0.8.5-VALIDATION.en.md',
    'docs/V0.8.5-EXTENDED-VALIDATION.md','docs/V0.8.5-EXTENDED-VALIDATION.en.md',
    'docs/V0.8.5-API-MATRIX.md','docs/V0.8.5-API-MATRIX.en.md'
)
$base = [IO.Compression.ZipFile]::OpenRead([IO.Path]::GetFullPath($BaseZip))
$archive = $null
$hashes = [ordered]@{}
try {
    [void][IO.Directory]::CreateDirectory((Split-Path -Parent $output))
    $archive = [IO.Compression.ZipFile]::Open($output,[IO.Compression.ZipArchiveMode]::Create)
    foreach ($entry in $base.Entries) {
        $name = $entry.FullName
        if ($name -eq 'manifest.json') { continue }
        if ($name -match '(^/|\\|(^|/)\.\.(/|$)|:)') { throw 'Unsafe archive entry.' }
        if ($name -eq 'ZenGinDevBridge.dll') { $bytes = Read-Entry $entry }
        else {
            $source = Join-Path $root $name
            if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing source file $name" }
            $bytes = [IO.File]::ReadAllBytes($source)
            if ($name -in @('README.md','README.en.md')) {
                # Contributor and security guidance lives in the source repository, outside the installer.
                $readme = [Text.Encoding]::UTF8.GetString($bytes)
                foreach ($document in @('CONTRIBUTING.md','CONTRIBUTING.en.md','SECURITY.md','SECURITY.en.md')) {
                    $readme = $readme.Replace("($document)","(https://github.com/Scammers7531/ZenGin-DevBridge/blob/$revision/$document)")
                }
                $bytes = [Text.UTF8Encoding]::new($false).GetBytes($readme)
            }
        }
        Write-Entry $archive $name $bytes
        $hashes[$name] = Hash-Bytes $bytes
    }
    foreach ($name in $extra) {
        if ($hashes.Contains($name)) { throw "Duplicate entry $name" }
        $bytes = [IO.File]::ReadAllBytes((Join-Path $root $name))
        Write-Entry $archive $name $bytes
        $hashes[$name] = Hash-Bytes $bytes
    }
    if ($hashes['ZenGinDevBridge.dll'] -ne 'B6EAED634E0B3DF07DFB5E8752F6E9169AA7B17349DA65ACBC72051F15E2BE42') {
        throw 'Unexpected native DLL.'
    }
    $manifest = [ordered]@{
        version='0.8.5'; plugin_version='0.8.0'; protocol_version=1; architecture='x86'; api_commands=85
        source_revision=$revision; native_source_revision='0ba33486c966e0cf8466343e5ed0f4065e953dd7'
        dll_sha256=$hashes['ZenGinDevBridge.dll']; files=$hashes
    } | ConvertTo-Json -Depth 10
    Write-Entry $archive 'manifest.json' ([Text.UTF8Encoding]::new($false).GetBytes($manifest + [Environment]::NewLine))
} finally {
    if ($archive) { $archive.Dispose() }
    $base.Dispose()
}
$verify = [IO.Compression.ZipFile]::OpenRead($output)
try {
    $manifestBytes = Read-Entry $verify.GetEntry('manifest.json')
    $manifest = [Text.Encoding]::UTF8.GetString($manifestBytes) | ConvertFrom-Json
    if ($verify.Entries.Count -ne $hashes.Count + 1) { throw 'Unexpected entry count.' }
    foreach ($property in $manifest.files.PSObject.Properties) {
        $entry = $verify.GetEntry($property.Name)
        if (-not $entry -or (Hash-Bytes (Read-Entry $entry)) -ne $property.Value) { throw "Hash mismatch: $($property.Name)" }
    }
} finally { $verify.Dispose() }
$zipHash = (Get-FileHash -LiteralPath $output -Algorithm SHA256).Hash
Set-Content -LiteralPath $sumPath -Value "$zipHash  $([IO.Path]::GetFileName($output))" -Encoding ascii
@{zip=$output;sha256=$zipHash;dll_sha256=$hashes['ZenGinDevBridge.dll'];files=$hashes.Count+1;bytes=(Get-Item -LiteralPath $output).Length} | ConvertTo-Json
