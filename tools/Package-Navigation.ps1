[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$BaseZip,
    [Parameter(Mandatory)][string]$Dll,
    [Parameter(Mandatory)][ValidatePattern('^[0-9A-Fa-f]{64}$')][string]$DllSha256,
    # ZenGinDevBridge.build.json, which scripts/build.ps1 writes next to the DLL.
    [Parameter(Mandatory)][string]$BuildRecord,
    [Parameter(Mandatory)][string]$OutputZip,
    [Parameter(Mandatory)][ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version,
    [Parameter(Mandatory)][ValidatePattern('^[0-9A-Fa-f]{64}$')][string]$BaseSha256,
    # Documents that the base archive does not contain, without the language suffix.
    [string[]]$ExtraDocs=@(),
    # Other repository files that the base archive does not contain.
    [string[]]$ExtraFiles=@()
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../scripts/DevBridge.BuildRecord.ps1')
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$releaseRoot=[IO.Path]::GetFullPath((Join-Path $root 'build/releases'))
$output=[IO.Path]::GetFullPath($OutputZip)
if(!$output.StartsWith($releaseRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Output must be inside build/releases'}
$sumPath=Join-Path (Split-Path -Parent $output) "SHA256SUMS-v$Version.txt"
if((Test-Path -LiteralPath $output) -or (Test-Path -LiteralPath $sumPath)){throw 'Output already exists'}
if((Get-FileHash -LiteralPath $BaseZip).Hash -ne $BaseSha256){throw 'Unexpected base archive'}
if((Get-FileHash -LiteralPath $Dll).Hash -ne $DllSha256){throw 'DLL hash mismatch'}
$binary=[IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Dll).Path)
$pe=[BitConverter]::ToInt32($binary,0x3c)
if($binary[0] -ne 0x4d -or $binary[1] -ne 0x5a -or [BitConverter]::ToUInt32($binary,$pe) -ne 0x4550 -or [BitConverter]::ToUInt16($binary,$pe+4) -ne 0x14c){throw 'DLL is not x86 PE'}
$revision=(& git -C $root rev-parse HEAD).Trim()
if($LASTEXITCODE -ne 0){throw 'Cannot determine revision'}
$changes=@(& git -C $root status --porcelain)
if($LASTEXITCODE -ne 0 -or $changes.Count){throw 'Commit changes before packaging'}
$record=Get-Content -LiteralPath $BuildRecord -Raw -Encoding UTF8 | ConvertFrom-Json
$problem=Get-DevBridgeBuildRecordProblem $record $DllSha256 $Version (Get-DevBridgeNativeInputs $root $revision)
if($problem){throw "Cannot package this DLL: $problem"}
Add-Type -AssemblyName System.IO.Compression.FileSystem
function Get-BytesHash([byte[]]$Bytes){[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($Bytes))}
function Read-ZipEntry($Entry){$stream=$Entry.Open();$memory=[IO.MemoryStream]::new();try{$stream.CopyTo($memory);return ,$memory.ToArray()}finally{$memory.Dispose();$stream.Dispose()}}
# Older base archives list historical Markdown files directly under docs/.
# Package them at their current paths so links between archived reports remain relative.
$archiveDocsRoot=Join-Path $root 'docs/archive'
$archivedDocs=if(Test-Path -LiteralPath $archiveDocsRoot -PathType Container){
    Get-ChildItem -LiteralPath $archiveDocsRoot -Recurse -File -Filter '*.md'
}
function Resolve-PackageSource([string]$Name){
    if($Name -match '(^/|\\|(^|/)\.\.(/|$)|:)'){throw "Invalid entry $Name"}
    if(Test-Path -LiteralPath (Join-Path $root $Name) -PathType Leaf){return $Name}
    if($Name -match '^docs/([^/]+\.md)$'){
        $leaf=$Matches[1]
        $matchesFound=@($archivedDocs | Where-Object Name -eq $leaf)
        if($matchesFound.Count -eq 1){return [IO.Path]::GetRelativePath($root,$matchesFound[0].FullName).Replace('\','/')}
        if($matchesFound.Count -gt 1){throw "Ambiguous archived document $Name"}
    }
    throw "Missing source $Name"
}
# Links to repository files that are not packaged become absolute; a link to nowhere stops the packaging.
function Resolve-PackageLinks([string]$Name,[string]$Text,[string[]]$Packaged,[string]$Revision){
    $folder=Split-Path -Parent $Name
    [regex]::Replace($Text,'\]\(([^)#\s]+)(#[^)\s]*)?\)',{
        param($match)
        $target=$match.Groups[1].Value
        if($target -match '^[a-z]+:'){return $match.Value}
        $full=[IO.Path]::GetFullPath((Join-Path (Join-Path $root $folder) $target))
        $relative=[IO.Path]::GetRelativePath($root,$full).Replace('\','/')
        if($relative -in $Packaged){return $match.Value}
        if($relative.StartsWith('..') -or !(Test-Path -LiteralPath $full)){throw "Broken link in ${Name}: $target"}
        $view=if(Test-Path -LiteralPath $full -PathType Container){'tree'}else{'blob'}
        "](https://github.com/Scammers7531/ZenGin-DevBridge/$view/$Revision/$relative$($match.Groups[2].Value))"
    })
}
function Write-ZipEntry($Archive,[string]$Name,[byte[]]$Bytes){
    $entry=$Archive.CreateEntry($Name,[IO.Compression.CompressionLevel]::Optimal)
    $entry.LastWriteTime=[DateTimeOffset]::new(2026,1,1,0,0,0,[TimeSpan]::Zero)
    $stream=$entry.Open();try{$stream.Write($Bytes,0,$Bytes.Length)}finally{$stream.Dispose()}
}
$extra=@(foreach($doc in $ExtraDocs){"docs/$doc.md";"docs/$doc.en.md"})+$ExtraFiles
$base=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $BaseZip).Path)
$archive=$null;$hashes=[ordered]@{}
try{
    [void][IO.Directory]::CreateDirectory((Split-Path -Parent $output))
    $archive=[IO.Compression.ZipFile]::Open($output,[IO.Compression.ZipArchiveMode]::Create)
    $packaged=@(foreach($name in (@($base.Entries | ForEach-Object FullName | Where-Object {$_ -ne 'manifest.json'})+$extra)){
        if($name -eq 'ZenGinDevBridge.dll'){$name}else{Resolve-PackageSource $name}
    })
    foreach($name in $packaged){
        if($name -match '(^/|\\|(^|/)\.\.(/|$)|:)' -or $hashes.Contains($name)){throw "Invalid or duplicate entry $name"}
        if($name -eq 'ZenGinDevBridge.dll'){$bytes=$binary}
        else{
            $source=Join-Path $root $name
            if(!(Test-Path -LiteralPath $source -PathType Leaf)){throw "Missing source $name"}
            $bytes=[IO.File]::ReadAllBytes($source)
            if($name -like '*.md'){
                $text=Resolve-PackageLinks $name ([Text.Encoding]::UTF8.GetString($bytes)) $packaged $revision
                $bytes=[Text.UTF8Encoding]::new($false).GetBytes($text)
            }
        }
        Write-ZipEntry $archive $name $bytes;$hashes[$name]=Get-BytesHash $bytes
    }
    $manifest=[ordered]@{version=$Version;plugin_version=$Version;protocol_version=1;architecture='x86';api_commands=97;
        source_revision=$revision;native_source_revision=$record.source_revision;dll_sha256=$hashes['ZenGinDevBridge.dll'];build=$record;files=$hashes} | ConvertTo-Json -Depth 10
    Write-ZipEntry $archive 'manifest.json' ([Text.UTF8Encoding]::new($false).GetBytes($manifest+[Environment]::NewLine))
}finally{if($archive){$archive.Dispose()};$base.Dispose()}
$verify=[IO.Compression.ZipFile]::OpenRead($output)
try{
    $manifest=([Text.Encoding]::UTF8.GetString((Read-ZipEntry $verify.GetEntry('manifest.json'))))|ConvertFrom-Json
    if($verify.Entries.Count -ne $hashes.Count+1){throw 'Unexpected entry count'}
    foreach($property in $manifest.files.PSObject.Properties){
        $entry=$verify.GetEntry($property.Name)
        if(!$entry -or (Get-BytesHash (Read-ZipEntry $entry)) -ne $property.Value){throw "Manifest mismatch $($property.Name)"}
    }
}finally{$verify.Dispose()}
$zipHash=(Get-FileHash -LiteralPath $output).Hash
Set-Content -LiteralPath $sumPath -Value "$zipHash  $([IO.Path]::GetFileName($output))" -Encoding ascii
@{zip=$output;sha256=$zipHash;dll_sha256=$DllSha256;entries=$hashes.Count+1;bytes=(Get-Item $output).Length}|ConvertTo-Json
