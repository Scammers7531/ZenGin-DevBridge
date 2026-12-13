[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$GameRoot,
    [Parameter(Mandatory = $true)][string]$Label
)

$ErrorActionPreference = 'Stop'
$GameRoot = [IO.Path]::GetFullPath($GameRoot)
$saveRoot = Join-Path $GameRoot 'saves'
if (-not (Test-Path -LiteralPath $saveRoot -PathType Container)) {
    Write-Warning "No saves directory at $saveRoot; no checkpoint was created."
    return
}

$backupRoot = Join-Path $GameRoot '_devbridge_backups\rotation'
$rotationScript = Join-Path $PSScriptRoot 'Rotate-DevBridgeBackups.ps1'
if (-not (Test-Path -LiteralPath $rotationScript -PathType Leaf)) {
    throw "Backup rotation script not found: $rotationScript"
}

$baselinePath = Join-Path $backupRoot 'baseline'
$rotationArguments = @{
    SourcePath = $saveRoot
    BackupRoot = $backupRoot
    Label = $Label
    Create = $true
}
if (-not (Test-Path -LiteralPath $baselinePath -PathType Container)) {
    $rotationArguments.Baseline = $true
}
& $rotationScript @rotationArguments
