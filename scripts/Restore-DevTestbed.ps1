[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [Parameter(Mandatory=$true)][string]$TestbedRoot,
    [string]$BackupId,                 # default: the newest backup
    [string]$BackupRoot,
    [string]$OfficialDll,              # install the official v0.4.0 DLL (rollback point) instead of a backup
    [switch]$KeepConfig
)
# Rolls the isolated testbed back. Only the Autorun DLL and the config file are touched; saves and other files never.
$ErrorActionPreference = 'Stop'
$OfficialV040Sha256 = '897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770'
$TestbedRoot = [IO.Path]::GetFullPath($TestbedRoot)
function Get-Sha256([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant() }
if ($TestbedRoot -match '(?i)GO3') { throw 'The path contains GO3: never a rollback target.' }
if (-not (Test-Path -LiteralPath (Join-Path $TestbedRoot '.devbridge-testbed'))) { throw 'No .devbridge-testbed marker: this is not the isolated testbed.' }
$running = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($TestbedRoot, [StringComparison]::OrdinalIgnoreCase) })
if ($running.Count -gt 0) { throw "A process from the testbed is running (PID $($running[0].Id)); close it normally first." }
$target = Join-Path (Join-Path (Join-Path $TestbedRoot 'System') 'Autorun') 'ZenGinDevBridge.dll'
$configTarget = Join-Path $TestbedRoot 'ZenGinDevBridge.config.json'
if ($OfficialDll) {
    $OfficialDll = [IO.Path]::GetFullPath($OfficialDll)
    if (-not (Test-Path -LiteralPath $OfficialDll -PathType Leaf)) { throw "DLL not found: $OfficialDll" }
    if ((Get-Sha256 $OfficialDll) -ne $OfficialV040Sha256) { throw "This is not the official v0.4.0 DLL (expected SHA-256 $OfficialV040Sha256)." }
    if ($PSCmdlet.ShouldProcess($target, 'install the official v0.4.0 DLL')) {
        [void][IO.Directory]::CreateDirectory((Split-Path -Parent $target))
        Copy-Item -LiteralPath $OfficialDll -Destination $target -Force
        Write-Host "Official v0.4.0 DLL installed (SHA-256 $OfficialV040Sha256)."
    }
    return
}
if (-not $BackupRoot) { $BackupRoot = Join-Path $TestbedRoot '_devbridge_backups' }
$BackupRoot = [IO.Path]::GetFullPath($BackupRoot)
if (-not (Test-Path -LiteralPath $BackupRoot -PathType Container)) { throw "No backups at $BackupRoot" }
if (-not $BackupId) { $BackupId = (Get-ChildItem -LiteralPath $BackupRoot -Directory | Sort-Object Name -Descending | Select-Object -First 1).Name }
if ($BackupId -notmatch '^[0-9]{8}-[0-9]{6}$') { throw 'BackupId must look like 20261212-130000.' }
$backupDir = Join-Path $BackupRoot $BackupId
$record = Get-Content -LiteralPath (Join-Path $backupDir 'deploy.json') -Raw | ConvertFrom-Json
if ($PSCmdlet.ShouldProcess($TestbedRoot, "restore backup $BackupId")) {
    if ($record.previous_dll.present) {
        $saved = Join-Path $backupDir 'ZenGinDevBridge.dll'
        if ((Get-Sha256 $saved) -ne ([string]$record.previous_dll.sha256).ToUpperInvariant()) { throw 'The backup DLL is damaged; nothing was changed.' }
        Copy-Item -LiteralPath $saved -Destination $target -Force
        Write-Host "Previous DLL restored (SHA-256 $($record.previous_dll.sha256))."
    } elseif (Test-Path -LiteralPath $target) {
        # There was no DLL before: remove only the file this tooling deployed.
        if ((Get-Sha256 $target) -eq ([string]$record.deployed_dll_sha256).ToUpperInvariant()) { Remove-Item -LiteralPath $target -Force; Write-Host 'The deployed DLL was removed (none existed before).' }
        else { Write-Host 'The DLL in Autorun is not the one this tooling deployed; left untouched.' }
    }
    if (-not $KeepConfig) {
        if ($record.previous_config.present) {
            $savedConfig = Join-Path $backupDir 'ZenGinDevBridge.config.json'
            if ((Get-Sha256 $savedConfig) -ne ([string]$record.previous_config.sha256).ToUpperInvariant()) { throw 'The backup config is damaged; the DLL was restored, the config was not.' }
            Copy-Item -LiteralPath $savedConfig -Destination $configTarget -Force
            Write-Host 'Previous config restored.'
        } elseif ($record.config_sample -ne 'none' -and (Test-Path -LiteralPath $configTarget)) {
            Write-Host 'There was no config before; the sample copied by Update-DevTestbed is left in place (delete it yourself if unwanted).'
        }
    }
}
