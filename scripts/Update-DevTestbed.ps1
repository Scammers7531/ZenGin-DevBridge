[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [Parameter(Mandatory=$true)][string]$TestbedRoot,        # game root of the ISOLATED testbed (never a production or GO3 install)
    [string]$PackagePath,                                    # ZenGinDevBridge-dev-*-win32.zip
    [string]$DllPath,                                        # alternative: a single DLL
    [string]$ExpectedDllSha256,
    [ValidateSet('none','safe','validation-testbed')][string]$ConfigSample = 'none',
    [string]$BackupRoot,
    [switch]$InitializeMarker                                # create .devbridge-testbed on first use (an explicit human decision)
)
# Safe deployment of a development candidate DLL into an isolated testbed.
# - Deploys only into a folder that carries the marker file .devbridge-testbed.
# - Refuses paths that look like a GO3 / GO3 DEV install and refuses while a Gothic process runs from the folder.
# - Backs up the existing Autorun DLL and config BEFORE touching them; never deletes saves, never resets git, never
#   writes outside <TestbedRoot>\System\Autorun, the config file and the backup folder.
# - Records source commit, plugin version and DLL SHA-256 in deploy.json next to the backup.
$ErrorActionPreference = 'Stop'
$TestbedRoot = [IO.Path]::GetFullPath($TestbedRoot)
function Get-Sha256([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant() }
if (-not (Test-Path -LiteralPath $TestbedRoot -PathType Container)) { throw "Testbed folder not found: $TestbedRoot" }
if ($TestbedRoot -match '(?i)GO3') { throw 'The path contains GO3: the private mod installs are never a deployment target.' }
if (-not (Test-Path -LiteralPath (Join-Path $TestbedRoot 'System') -PathType Container)) { throw 'The folder has no System subfolder: not a Gothic II game root.' }
$marker = Join-Path $TestbedRoot '.devbridge-testbed'
if (-not (Test-Path -LiteralPath $marker)) {
    if (-not $InitializeMarker) { throw "No .devbridge-testbed marker in $TestbedRoot. If this really is the isolated testbed, rerun once with -InitializeMarker." }
    if ($PSCmdlet.ShouldProcess($marker, 'create testbed marker')) { [IO.File]::WriteAllText($marker, "ZenGin DevBridge isolated testbed`n", [Text.UTF8Encoding]::new($false)) }
}
$running = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($TestbedRoot, [StringComparison]::OrdinalIgnoreCase) })
if ($running.Count -gt 0) { throw "A process from the testbed is running (PID $($running[0].Id)); close it normally first. This script never terminates processes." }
if ([bool]$PackagePath -eq [bool]$DllPath) { throw 'Provide exactly one of -PackagePath or -DllPath.' }

$work = Join-Path ([IO.Path]::GetTempPath()) ('devbridge-deploy-' + [Guid]::NewGuid().ToString('N'))
$manifest = $null
try {
    if ($PackagePath) {
        $PackagePath = [IO.Path]::GetFullPath($PackagePath)
        $verifier = Join-Path $PSScriptRoot 'Test-DevPackage.ps1'
        & $verifier -PackagePath $PackagePath
        if ($LASTEXITCODE -ne 0) { throw 'Package verification failed; nothing was deployed.' }
        [void][IO.Directory]::CreateDirectory($work)
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        [IO.Compression.ZipFile]::ExtractToDirectory($PackagePath, $work)
        $packageRoot = (Get-ChildItem -LiteralPath $work -Directory | Select-Object -First 1).FullName
        $DllPath = Join-Path $packageRoot 'ZenGinDevBridge.dll'
        $manifest = Get-Content -LiteralPath (Join-Path $packageRoot 'MANIFEST.json') -Raw | ConvertFrom-Json
        $configSource = if ($ConfigSample -ne 'none') { Join-Path $packageRoot "config-samples/ZenGinDevBridge.config.$ConfigSample.json" } else { $null }
    } else {
        $DllPath = [IO.Path]::GetFullPath($DllPath)
        if ($ConfigSample -ne 'none') {
            $configSource = Join-Path (Join-Path $PSScriptRoot '..') "config-samples/ZenGinDevBridge.config.$ConfigSample.json"
        } else { $configSource = $null }
    }
    if (-not (Test-Path -LiteralPath $DllPath -PathType Leaf)) { throw "DLL not found: $DllPath" }
    $newSha = Get-Sha256 $DllPath
    if ($ExpectedDllSha256 -and $newSha -ne $ExpectedDllSha256.ToUpperInvariant()) { throw "DLL SHA-256 $newSha does not match -ExpectedDllSha256." }
    $bytes = [IO.File]::ReadAllBytes($DllPath)
    if ($bytes.Length -lt 0x100 -or $bytes[0] -ne 0x4D -or $bytes[1] -ne 0x5A) { throw 'The file is not a PE image.' }
    $machine = [BitConverter]::ToUInt16($bytes, [BitConverter]::ToInt32($bytes, 0x3C) + 4)
    if ($machine -ne 0x14C) { throw ("The DLL is not x86 (machine 0x{0:X}); Gothic II NotR needs a 32-bit plugin." -f $machine) }
    if ($configSource -and -not (Test-Path -LiteralPath $configSource -PathType Leaf)) { throw "Config sample not found: $configSource" }

    $autorun = Join-Path (Join-Path $TestbedRoot 'System') 'Autorun'
    $target = Join-Path $autorun 'ZenGinDevBridge.dll'
    $configTarget = Join-Path $TestbedRoot 'ZenGinDevBridge.config.json'
    if (-not $BackupRoot) { $BackupRoot = Join-Path $TestbedRoot '_devbridge_backups' }
    $BackupRoot = [IO.Path]::GetFullPath($BackupRoot)
    $backupId = (Get-Date -Format 'yyyyMMdd-HHmmss')
    $backupDir = Join-Path $BackupRoot $backupId
    $record = [ordered]@{
        backup_id = $backupId; created_utc = [DateTime]::UtcNow.ToString('o'); testbed_root_name = (Split-Path -Leaf $TestbedRoot)
        previous_dll = $null; previous_config = $null
        deployed_dll_sha256 = $newSha; plugin_version = $(if ($manifest) { $manifest.plugin_version } else { $null })
        source_commit = $(if ($manifest) { $manifest.source_commit } else { $null }); config_sample = $ConfigSample
    }
    if ($PSCmdlet.ShouldProcess($TestbedRoot, "back up and deploy DLL $newSha")) {
        [void][IO.Directory]::CreateDirectory($backupDir)
        [void][IO.Directory]::CreateDirectory($autorun)
        if (Test-Path -LiteralPath $target -PathType Leaf) {
            Copy-Item -LiteralPath $target -Destination (Join-Path $backupDir 'ZenGinDevBridge.dll') -Force
            $record.previous_dll = [ordered]@{ present = $true; sha256 = Get-Sha256 $target }
        } else { $record.previous_dll = [ordered]@{ present = $false } }
        if (Test-Path -LiteralPath $configTarget -PathType Leaf) {
            Copy-Item -LiteralPath $configTarget -Destination (Join-Path $backupDir 'ZenGinDevBridge.config.json') -Force
            $record.previous_config = [ordered]@{ present = $true; sha256 = Get-Sha256 $configTarget }
        } else { $record.previous_config = [ordered]@{ present = $false } }
        # The backup must be intact before anything is overwritten.
        foreach ($pair in @(@($record.previous_dll, 'ZenGinDevBridge.dll'), @($record.previous_config, 'ZenGinDevBridge.config.json'))) {
            if ($pair[0].present -and (Get-Sha256 (Join-Path $backupDir $pair[1])) -ne $pair[0].sha256) { throw "Backup of $($pair[1]) does not match the original; nothing was changed." }
        }
        [IO.File]::WriteAllText((Join-Path $backupDir 'deploy.json'), (ConvertTo-Json -InputObject $record -Depth 10), [Text.UTF8Encoding]::new($false))
        Copy-Item -LiteralPath $DllPath -Destination $target -Force
        if ((Get-Sha256 $target) -ne $newSha) { throw 'The deployed DLL does not match the source (copy failed); restore with Restore-DevTestbed.ps1.' }
        if ($configSource) { Copy-Item -LiteralPath $configSource -Destination $configTarget -Force }
        Write-Host "Deployed DLL SHA-256 $newSha to $target"
        Write-Host "Backup: $backupDir (restore with scripts/Restore-DevTestbed.ps1 -TestbedRoot '$TestbedRoot' -BackupId $backupId)"
        Write-Host 'Next: start Gothic II in the testbed, then run client/powershell/Invoke-DevBridgeLocalValidation.ps1 -Profile smoke.'
    }
} finally {
    if (Test-Path -LiteralPath $work) {
        $resolved = [IO.Path]::GetFullPath($work); $tempParent = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
        if ($resolved.StartsWith($tempParent, [StringComparison]::OrdinalIgnoreCase) -and $resolved -ne $tempParent.TrimEnd([IO.Path]::DirectorySeparatorChar)) { Remove-Item -LiteralPath $resolved -Recurse -Force }
    }
}
