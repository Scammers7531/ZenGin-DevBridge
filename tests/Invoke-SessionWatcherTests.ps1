[CmdletBinding()]
param(
    [string]$Watcher = (Join-Path $PSScriptRoot '..\client\powershell\Watch-DevBridgeSession.ps1')
)

$ErrorActionPreference = 'Stop'
$Watcher = [IO.Path]::GetFullPath($Watcher)
$PowerShellPath = (Get-Command pwsh -ErrorAction Stop).Source
$tempRoot = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-session-watch-test-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory((Join-Path $tempRoot 'System'))
[IO.File]::WriteAllBytes((Join-Path $tempRoot 'System\Gothic2.exe'),[byte[]](0x4D,0x5A))

try {
    $outputPath = Join-Path $tempRoot 'watch.json'
    $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-Once','-OutputPath',$outputPath)) { [void]$start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
    try {
        [void]$process.Start(); $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(15000)) { $process.Kill($true); throw 'One-shot watcher test exceeded 15 seconds.' }
        if ($process.ExitCode -ne 0) { throw "One-shot watcher failed: $($stderr.GetAwaiter().GetResult())" }
        $rows = Get-Content -LiteralPath $outputPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if (@($rows).Count -ne 1 -or $rows[0].state -ne 'not_running') { throw 'Watcher did not report the absent Gothic process as not_running.' }
        if (-not $rows[0].executable_path.Equals((Join-Path $tempRoot 'System\Gothic2.exe'),[StringComparison]::OrdinalIgnoreCase)) { throw 'Watcher reported an unexpected executable path.' }
    } finally { $process.Dispose() }

    $source = Get-Content -LiteralPath $Watcher -Raw -Encoding UTF8
    if ($source -match '(?i)Stop-Process|Start-Process|\.Kill\(') { throw 'Watcher source contains a process control operation.' }
    'PASS: watcher reports an absent process without starting or stopping anything'
    'PASS: watcher targets the canonical executable under the selected game root'
} finally {
    $resolvedTemp = [IO.Path]::GetFullPath($tempRoot)
    $systemTemp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolvedTemp.StartsWith($systemTemp,[StringComparison]::OrdinalIgnoreCase) -and
        (Split-Path -Parent $resolvedTemp) -eq $systemTemp.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
    } else { throw 'Refusing to remove watcher test data outside the system temp directory.' }
}
