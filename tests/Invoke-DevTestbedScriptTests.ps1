[CmdletBinding()]
param(
    [string]$UpdateScript = (Join-Path $PSScriptRoot '..\scripts\Update-DevTestbed.ps1'),
    [string]$RestoreScript = (Join-Path $PSScriptRoot '..\scripts\Restore-DevTestbed.ps1')
)
# Tests of the testbed deployment and rollback scripts on a throw-away folder with fake PE files. They prove the
# safety gates and the backup/restore logic; they say nothing about the game.
$ErrorActionPreference = 'Stop'
$UpdateScript = [IO.Path]::GetFullPath($UpdateScript); $RestoreScript = [IO.Path]::GetFullPath($RestoreScript)
$PowerShellPath = (Get-Command pwsh -ErrorAction Stop).Source
$root = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-testbed-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$failures = 0
function Check([bool]$Ok, [string]$Name) { if ($Ok) { Write-Host "PASS: $Name" } else { Write-Host "FAIL: $Name"; $script:failures++ } }
function Sha([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant() }
function Invoke-Pwsh([string[]]$Arguments) {
    $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in (@('-NoProfile','-File') + $Arguments)) { [void]$start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
    try {
        [void]$process.Start(); $out = $process.StandardOutput.ReadToEndAsync(); $err = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(120000)) { $process.Kill($true); throw 'process exceeded its limit' }
        return [pscustomobject]@{ Code = $process.ExitCode; Out = $out.GetAwaiter().GetResult(); Err = $err.GetAwaiter().GetResult() }
    } finally { $process.Dispose() }
}
function New-FakePe([string]$Path, [int]$Machine, [byte]$Marker) {
    $bytes = New-Object byte[] 512
    $bytes[0] = 0x4D; $bytes[1] = 0x5A; $bytes[0x3C] = 0x80
    $bytes[0x80] = 0x50; $bytes[0x81] = 0x45
    $bytes[0x84] = [byte]($Machine -band 0xFF); $bytes[0x85] = [byte]($Machine -shr 8)
    $bytes[0x100] = $Marker
    [IO.File]::WriteAllBytes($Path, $bytes)
}
function New-Testbed([string]$Name) {
    $dir = Join-Path $root $Name
    [void][IO.Directory]::CreateDirectory((Join-Path $dir 'System\Autorun'))
    [void][IO.Directory]::CreateDirectory((Join-Path $dir 'Saves'))
    [IO.File]::WriteAllText((Join-Path $dir 'Saves\savegame1.sav'), 'precious save')
    return $dir
}
try {
    $dllNew = Join-Path $root 'new.dll'; New-FakePe $dllNew 0x14C 1
    $dllX64 = Join-Path $root 'x64.dll'; New-FakePe $dllX64 0x8664 2
    $notPe = Join-Path $root 'notpe.dll'; [IO.File]::WriteAllText($notPe, 'hello')
    $dllOld = Join-Path $root 'old.dll'; New-FakePe $dllOld 0x14C 3
    $newSha = Sha $dllNew

    # ---- gates ----
    $go3 = New-Testbed 'GO3-test'
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $go3, '-DllPath', $dllNew, '-InitializeMarker')
    Check ($r.Code -ne 0 -and -not (Test-Path (Join-Path $go3 'System\Autorun\ZenGinDevBridge.dll'))) 'a path containing GO3 is refused and nothing is written'
    $bed = New-Testbed 'bed'
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $bed, '-DllPath', $dllNew)
    Check ($r.Code -ne 0 -and -not (Test-Path (Join-Path $bed '.devbridge-testbed'))) 'no marker and no -InitializeMarker: refused'
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', (Join-Path $root 'missing'), '-DllPath', $dllNew)
    Check ($r.Code -ne 0) 'missing testbed folder is refused'
    $noSystem = Join-Path $root 'nosystem'; [void][IO.Directory]::CreateDirectory($noSystem)
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $noSystem, '-DllPath', $dllNew, '-InitializeMarker')
    Check ($r.Code -ne 0) 'a folder without System is refused'
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $bed, '-DllPath', $dllX64, '-InitializeMarker')
    Check ($r.Code -ne 0 -and -not (Test-Path (Join-Path $bed 'System\Autorun\ZenGinDevBridge.dll'))) 'an x64 DLL is refused'
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $bed, '-DllPath', $notPe, '-InitializeMarker')
    Check ($r.Code -ne 0) 'a non-PE file is refused'
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $bed, '-DllPath', $dllNew, '-ExpectedDllSha256', ('0' * 64), '-InitializeMarker')
    Check ($r.Code -ne 0 -and -not (Test-Path (Join-Path $bed 'System\Autorun\ZenGinDevBridge.dll'))) 'wrong -ExpectedDllSha256 is refused'
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $bed, '-InitializeMarker')
    Check ($r.Code -ne 0) 'neither -PackagePath nor -DllPath is refused'
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $bed, '-DllPath', $dllNew, '-InitializeMarker', '-WhatIf')
    Check ($r.Code -eq 0 -and -not (Test-Path (Join-Path $bed 'System\Autorun\ZenGinDevBridge.dll')) -and -not (Test-Path (Join-Path $bed '_devbridge_backups'))) '-WhatIf changes nothing'

    # ---- first deployment into an empty Autorun ----
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $bed, '-DllPath', $dllNew, '-ExpectedDllSha256', $newSha.ToLowerInvariant(), '-InitializeMarker', '-ConfigSample', 'safe')
    $target = Join-Path $bed 'System\Autorun\ZenGinDevBridge.dll'
    Check ($r.Code -eq 0 -and (Test-Path $target) -and (Sha $target) -eq $newSha) 'first deployment copies the DLL (expected hash accepted case-insensitively)'
    Check (Test-Path (Join-Path $bed 'ZenGinDevBridge.config.json')) 'the config sample is deployed'
    Check ((Get-Content (Join-Path $bed 'Saves\savegame1.sav') -Raw) -eq 'precious save') 'saves are untouched'
    $backups = @(Get-ChildItem (Join-Path $bed '_devbridge_backups') -Directory)
    Check ($backups.Count -eq 1 -and (Test-Path (Join-Path $backups[0].FullName 'deploy.json'))) 'a backup record exists'
    $record = Get-Content (Join-Path $backups[0].FullName 'deploy.json') -Raw | ConvertFrom-Json
    Check (-not $record.previous_dll.present -and $record.deployed_dll_sha256 -eq $newSha) 'the record says there was no previous DLL'

    # ---- rollback of the first deployment removes only the deployed DLL ----
    $r = Invoke-Pwsh @($RestoreScript, '-TestbedRoot', $bed)
    Check ($r.Code -eq 0 -and -not (Test-Path $target)) 'restore removes a DLL that did not exist before'

    # ---- second deployment over an existing DLL and config, then restore ----
    Copy-Item $dllOld $target
    [IO.File]::WriteAllText((Join-Path $bed 'ZenGinDevBridge.config.json'), '{"config_version":1,"allow_player_control":true}')
    $oldSha = Sha $dllOld; $oldConfigSha = Sha (Join-Path $bed 'ZenGinDevBridge.config.json')
    Start-Sleep -Seconds 2   # the backup id has one-second resolution
    $r = Invoke-Pwsh @($UpdateScript, '-TestbedRoot', $bed, '-DllPath', $dllNew, '-ConfigSample', 'validation-testbed')
    Check ($r.Code -eq 0 -and (Sha $target) -eq $newSha) 'second deployment replaces the DLL'
    $latest = (Get-ChildItem (Join-Path $bed '_devbridge_backups') -Directory | Sort-Object Name -Descending | Select-Object -First 1)
    Check ((Sha (Join-Path $latest.FullName 'ZenGinDevBridge.dll')) -eq $oldSha) 'the previous DLL is in the backup with the same hash'
    Check ((Sha (Join-Path $latest.FullName 'ZenGinDevBridge.config.json')) -eq $oldConfigSha) 'the previous config is in the backup with the same hash'
    $r = Invoke-Pwsh @($RestoreScript, '-TestbedRoot', $bed, '-BackupId', $latest.Name)
    Check ($r.Code -eq 0 -and (Sha $target) -eq $oldSha -and (Sha (Join-Path $bed 'ZenGinDevBridge.config.json')) -eq $oldConfigSha) 'restore returns the previous DLL and config'
    Check ((Get-Content (Join-Path $bed 'Saves\savegame1.sav') -Raw) -eq 'precious save') 'saves are still untouched after rollback'

    # ---- restore gates ----
    $r = Invoke-Pwsh @($RestoreScript, '-TestbedRoot', $bed, '-BackupId', 'not-an-id')
    Check ($r.Code -ne 0) 'a malformed BackupId is refused'
    $r = Invoke-Pwsh @($RestoreScript, '-TestbedRoot', $bed, '-OfficialDll', $dllNew)
    Check ($r.Code -ne 0 -and (Sha $target) -eq $oldSha) 'a DLL that is not the official v0.4.0 build is refused'
    $unmarked = New-Testbed 'unmarked'
    $r = Invoke-Pwsh @($RestoreScript, '-TestbedRoot', $unmarked)
    Check ($r.Code -ne 0) 'restore refuses a folder without the marker'
    $r = Invoke-Pwsh @($RestoreScript, '-TestbedRoot', $go3)
    Check ($r.Code -ne 0) 'restore refuses a GO3 path'

    # ---- damaged backup is detected before anything is overwritten ----
    [IO.File]::WriteAllBytes((Join-Path $latest.FullName 'ZenGinDevBridge.dll'), [byte[]](1,2,3))
    Copy-Item $dllNew $target -Force
    $r = Invoke-Pwsh @($RestoreScript, '-TestbedRoot', $bed, '-BackupId', $latest.Name)
    Check ($r.Code -ne 0 -and (Sha $target) -eq $newSha) 'a damaged backup is refused and the current DLL is left alone'
} finally {
    $resolved = [IO.Path]::GetFullPath($root); $tempParent = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolved.StartsWith($tempParent, [StringComparison]::OrdinalIgnoreCase) -and (Split-Path -Parent $resolved) -eq $tempParent.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
if ($failures -gt 0) { Write-Host "$failures check(s) failed"; exit 1 }
Write-Host 'All testbed script checks passed'
