[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string[]]$Path,
    [string]$Operation = 'operation'
)

$ErrorActionPreference = 'Stop'
$minimumFreeGiB = 2.0
if ($env:DEVBRIDGE_MIN_FREE_GIB) {
    $parsedMinimum = 0.0
    $parsed = [double]::TryParse(
        $env:DEVBRIDGE_MIN_FREE_GIB,
        [Globalization.NumberStyles]::Float,
        [Globalization.CultureInfo]::InvariantCulture,
        [ref]$parsedMinimum
    )
    if (-not $parsed -or $parsedMinimum -lt 0.25 -or $parsedMinimum -gt 1024) {
        throw 'DEVBRIDGE_MIN_FREE_GIB must be a number from 0.25 to 1024.'
    }
    $minimumFreeGiB = $parsedMinimum
}

$minimumBytes = [long][math]::Ceiling($minimumFreeGiB * 1GB)
$checkedVolumes = @{}
foreach ($candidatePath in $Path) {
    if ([string]::IsNullOrWhiteSpace($candidatePath)) { continue }
    $fullPath = [IO.Path]::GetFullPath($candidatePath)
    $volumeRoot = [IO.Path]::GetPathRoot($fullPath)
    if (-not $volumeRoot) { throw "Cannot determine the volume for '$candidatePath'." }
    $key = $volumeRoot.ToUpperInvariant()
    if ($checkedVolumes.ContainsKey($key)) { continue }

    $drive = [IO.DriveInfo]::new($volumeRoot)
    if (-not $drive.IsReady) { throw "Volume '$volumeRoot' is not ready; $Operation was stopped." }
    $checkedVolumes[$key] = $true
    if ($drive.AvailableFreeSpace -lt $minimumBytes) {
        $availableGiB = [math]::Round($drive.AvailableFreeSpace / 1GB, 2)
        throw ("DevBridge {0} stopped: {1} has {2} GiB free; the minimum is {3} GiB. " -f $Operation, $volumeRoot, $availableGiB, $minimumFreeGiB) +
            'Free space or set DEVBRIDGE_MIN_FREE_GIB to a lower safe threshold before retrying.'
    }
}

if ($checkedVolumes.Count -eq 0) { throw 'No paths were provided for the disk-space check.' }
