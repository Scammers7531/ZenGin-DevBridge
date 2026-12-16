[CmdletBinding(SupportsShouldProcess = $true, ConfirmImpact = 'High')]
param(
    [Parameter(Mandatory = $true)][string]$SourcePath,
    [string]$BackupRoot,
    [string]$Label = 'checkpoint',
    [switch]$Create,
    [switch]$Baseline,
    [switch]$PruneExactDuplicates
)

$ErrorActionPreference = 'Stop'
$projectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
if (-not $BackupRoot) { $BackupRoot = Join-Path $projectRoot 'build\testbed\_rotating-backups' }
$SourcePath = [IO.Path]::GetFullPath($SourcePath)
$BackupRoot = [IO.Path]::GetFullPath($BackupRoot)
$manifestName = '.devbridge-backup-manifest.json'

if (-not (Test-Path -LiteralPath $SourcePath -PathType Container)) {
    throw "Backup source does not exist: $SourcePath"
}
$sourcePrefix = $SourcePath.TrimEnd('\') + '\'
$backupPrefix = $BackupRoot.TrimEnd('\') + '\'
if ($SourcePath.Equals($BackupRoot, [StringComparison]::OrdinalIgnoreCase) -or
    $BackupRoot.StartsWith($sourcePrefix, [StringComparison]::OrdinalIgnoreCase) -or
    $SourcePath.StartsWith($backupPrefix, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'SourcePath and BackupRoot must be separate, non-overlapping directories.'
}

function Get-TreeManifest([string]$Path) {
    $base = [IO.Path]::GetFullPath($Path).TrimEnd([IO.Path]::DirectorySeparatorChar)
    $directories = @(Get-ChildItem -LiteralPath $base -Force -Recurse -Directory)
    foreach ($directory in $directories) {
        if (($directory.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
            throw "Backup trees may not contain links or reparse points: $($directory.FullName)"
        }
    }
    $items = @(Get-ChildItem -LiteralPath $base -Force -Recurse -File)
    $rows = [System.Collections.Generic.List[object]]::new()
    $canonical = [System.Collections.Generic.List[string]]::new()
    [long]$bytes = 0
    foreach ($item in $items) {
        if ($item.Name -eq $manifestName) { continue }
        if (($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
            throw "Backup trees may not contain links or reparse points: $($item.FullName)"
        }
        $relative = $item.FullName.Substring($base.Length).TrimStart('\').Replace('\', '/')
        $hash = (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash
        $bytes += $item.Length
        $canonical.Add("$relative`t$($item.Length)`t$hash")
        $rows.Add([pscustomobject]@{ path = $relative; bytes = $item.Length; sha256 = $hash })
    }
    $ordered = @($canonical | Sort-Object -CaseSensitive)
    $payload = [Text.Encoding]::UTF8.GetBytes(($ordered -join "`n"))
    $treeHash = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($payload))
    return [pscustomobject]@{ files = $rows; file_count = $rows.Count; bytes = $bytes; manifest_sha256 = $treeHash }
}

function Get-BackupDirectories([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) { return @() }
    return @(Get-ChildItem -LiteralPath $Path -Directory -Force | Where-Object { $_.Name -ne '.git' })
}

$sourceManifest = Get-TreeManifest $SourcePath
$existing = [System.Collections.Generic.List[object]]::new()
foreach ($directory in (Get-BackupDirectories $BackupRoot)) {
    $manifest = Get-TreeManifest $directory.FullName
    $existing.Add([pscustomobject]@{ path = $directory.FullName; manifest = $manifest.manifest_sha256; files = $manifest.file_count; bytes = $manifest.bytes; modified = $directory.LastWriteTimeUtc })
}

if ($Create) {
    $match = $existing | Where-Object { $_.manifest -eq $sourceManifest.manifest_sha256 } | Select-Object -First 1
    if ($match) {
        Write-Output "Identical verified backup already exists: $($match.path)"
    } else {
        $volume = [IO.Path]::GetPathRoot($BackupRoot)
        $drive = [IO.DriveInfo]::new($volume)
        $reserve = 1GB
        if (-not $drive.IsReady -or $drive.AvailableFreeSpace -lt ($sourceManifest.bytes + $reserve)) {
            throw "Insufficient free space on $volume; require source size plus 1 GiB reserve."
        }
        & (Join-Path $PSScriptRoot '..\scripts\Assert-DevBridgeDiskSpace.ps1') -Path @($BackupRoot) -Operation 'backup checkpoint'
        New-Item -ItemType Directory -Force -Path $BackupRoot | Out-Null
        $safeLabel = ($Label -replace '[^A-Za-z0-9._-]', '-')
        $destination = if ($Baseline) {
            Join-Path $BackupRoot 'baseline'
        } else {
            Join-Path $BackupRoot ("{0}-{1}" -f (Get-Date -Format 'yyyyMMdd-HHmmss'), $safeLabel)
        }
        if (Test-Path -LiteralPath $destination) { throw "Checkpoint destination already exists: $destination" }
        New-Item -ItemType Directory -Path $destination | Out-Null
        & robocopy $SourcePath $destination /E /COPY:DAT /DCOPY:DAT /R:2 /W:2 /XJ /NP /NFL /NDL /NJH /NJS
        $robocopyExitCode = $LASTEXITCODE
        if ($robocopyExitCode -ge 8) { throw "Checkpoint copy failed with robocopy exit code $robocopyExitCode" }
        $global:LASTEXITCODE = 0
        $copied = Get-TreeManifest $destination
        if ($copied.manifest_sha256 -ne $sourceManifest.manifest_sha256) {
            throw "Checkpoint verification failed; preserve both source and destination for recovery: $destination"
        }
        [ordered]@{
            format = 1
            files = $sourceManifest.files
            file_count = $sourceManifest.file_count
            bytes = $sourceManifest.bytes
            manifest_sha256 = $sourceManifest.manifest_sha256
        } | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $destination $manifestName) -Encoding UTF8
        Write-Output "Verified checkpoint created: $destination ($($copied.file_count) files; $($copied.bytes) bytes; SHA256 $($copied.manifest_sha256))"
        $existing.Add([pscustomobject]@{ path = $destination; manifest = $copied.manifest_sha256; files = $copied.file_count; bytes = $copied.bytes; modified = [DateTime]::UtcNow })
    }
}

$duplicateGroups = @($existing | Group-Object manifest | Where-Object Count -GT 1)
foreach ($group in $duplicateGroups) {
    $ordered = @($group.Group | Sort-Object modified -Descending)
    $keeper = $ordered | Where-Object { (Split-Path $_.path -Leaf) -ieq 'baseline' } | Select-Object -First 1
    if (-not $keeper) { $keeper = $ordered[0] }
    foreach ($duplicate in ($ordered | Where-Object { $_.path -ne $keeper.path })) {
        if ((Split-Path $duplicate.path -Leaf) -ieq 'baseline') { continue }
        if ($PruneExactDuplicates -and $PSCmdlet.ShouldProcess($duplicate.path, "Remove verified duplicate; identical to $($keeper.path)")) {
            $again = Get-TreeManifest $duplicate.path
            $keepAgain = Get-TreeManifest $keeper.path
            if ($again.manifest_sha256 -ne $keepAgain.manifest_sha256) {
                throw "Duplicate changed during verification; refusing to remove: $($duplicate.path)"
            }
            Remove-Item -LiteralPath $duplicate.path -Recurse -Force
            Write-Output "Removed verified duplicate: $($duplicate.path)"
        } else {
            Write-Output "Duplicate candidate (preserved; rerun with -PruneExactDuplicates to remove): $($duplicate.path) == $($keeper.path)"
        }
    }
}

Write-Output "Source manifest: files=$($sourceManifest.file_count), bytes=$($sourceManifest.bytes), sha256=$($sourceManifest.manifest_sha256)"
Write-Output "Unique backup sets retained: $(@($existing | Select-Object -ExpandProperty manifest -Unique).Count); exact duplicate groups: $($duplicateGroups.Count)"
$global:LASTEXITCODE = 0
