[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$BaseZip,
    [Parameter(Mandatory)][string]$Dll,
    [Parameter(Mandatory)][string]$NativeRevision,
    [Parameter(Mandatory)][string]$DllSha256,
    [Parameter(Mandatory)][string]$OutputZip
)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$releaseRoot=[IO.Path]::GetFullPath((Join-Path $root 'build/releases'))
$output=[IO.Path]::GetFullPath($OutputZip)
if(!$output.StartsWith($releaseRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Output must be inside build/releases'}
$sumPath=Join-Path (Split-Path -Parent $output) 'SHA256SUMS-v0.9.0.txt'
if((Test-Path -LiteralPath $output) -or (Test-Path -LiteralPath $sumPath)){throw 'Output already exists'}
if((Get-FileHash -LiteralPath $BaseZip).Hash -ne '81C4438DD39821399A83D4A014B86B51747A3415058D199D16A04762C29D68BD'){throw 'Unexpected base archive'}
if((Get-FileHash -LiteralPath $Dll).Hash -ne $DllSha256){throw 'DLL hash mismatch'}
$binary=[IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Dll).Path)
$pe=[BitConverter]::ToInt32($binary,0x3c)
if($binary[0] -ne 0x4d -or $binary[1] -ne 0x5a -or [BitConverter]::ToUInt32($binary,$pe) -ne 0x4550 -or [BitConverter]::ToUInt16($binary,$pe+4) -ne 0x14c){throw 'DLL is not x86 PE'}
$revision=(& git -C $root rev-parse HEAD).Trim()
if($LASTEXITCODE -ne 0){throw 'Cannot determine revision'}
$changes=@(& git -C $root status --porcelain)
if($LASTEXITCODE -ne 0 -or $changes.Count){throw 'Commit changes before packaging'}
& git -C $root merge-base --is-ancestor $NativeRevision $revision
if($LASTEXITCODE -ne 0){throw 'Native revision is not an ancestor'}
Add-Type -AssemblyName System.IO.Compression.FileSystem
function Get-BytesHash([byte[]]$Bytes){[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($Bytes))}
function Read-ZipEntry($Entry){$stream=$Entry.Open();$memory=[IO.MemoryStream]::new();try{$stream.CopyTo($memory);return ,$memory.ToArray()}finally{$memory.Dispose();$stream.Dispose()}}
function Write-ZipEntry($Archive,[string]$Name,[byte[]]$Bytes){
    $entry=$Archive.CreateEntry($Name,[IO.Compression.CompressionLevel]::Optimal)
    $entry.LastWriteTime=[DateTimeOffset]::new(2026,1,1,0,0,0,[TimeSpan]::Zero)
    $stream=$entry.Open();try{$stream.Write($Bytes,0,$Bytes.Length)}finally{$stream.Dispose()}
}
$extra=@('docs/V0.9.0-NAVIGATION-RESEARCH.md','docs/V0.9.0-NAVIGATION-RESEARCH.en.md',
    'docs/V0.9.0-NAVIGATION-VALIDATION.md','docs/V0.9.0-NAVIGATION-VALIDATION.en.md')
$base=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $BaseZip).Path)
$archive=$null;$hashes=[ordered]@{}
try{
    [void][IO.Directory]::CreateDirectory((Split-Path -Parent $output))
    $archive=[IO.Compression.ZipFile]::Open($output,[IO.Compression.ZipArchiveMode]::Create)
    foreach($name in @($base.Entries|ForEach-Object FullName|Where-Object {$_ -ne 'manifest.json'})+$extra){
        if($name -match '(^/|\\|(^|/)\.\.(/|$)|:)' -or $hashes.Contains($name)){throw "Invalid or duplicate entry $name"}
        if($name -eq 'ZenGinDevBridge.dll'){$bytes=$binary}
        else{
            $source=Join-Path $root $name
            if(!(Test-Path -LiteralPath $source -PathType Leaf)){throw "Missing source $name"}
            $bytes=[IO.File]::ReadAllBytes($source)
            if($name -in @('README.md','README.en.md')){
                $readme=[Text.Encoding]::UTF8.GetString($bytes)
                foreach($doc in @('CONTRIBUTING.md','CONTRIBUTING.en.md','SECURITY.md','SECURITY.en.md')){
                    $readme=$readme.Replace("($doc)","(https://github.com/Scammers7531/ZenGin-DevBridge/blob/$revision/$doc)")
                }
                $bytes=[Text.UTF8Encoding]::new($false).GetBytes($readme)
            }
        }
        Write-ZipEntry $archive $name $bytes;$hashes[$name]=Get-BytesHash $bytes
    }
    $manifest=[ordered]@{version='0.9.0';plugin_version='0.9.0';protocol_version=1;architecture='x86';api_commands=85;
        source_revision=$revision;native_source_revision=$NativeRevision;dll_sha256=$hashes['ZenGinDevBridge.dll'];files=$hashes} | ConvertTo-Json -Depth 10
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
