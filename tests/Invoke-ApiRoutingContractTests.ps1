[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$native=Get-Content -LiteralPath (Join-Path $root 'src/Plugin.ipp') -Raw
$runner=Get-Content -LiteralPath (Join-Path $root 'client/powershell/Invoke-DevBridgeTestSequence.ps1') -Raw
$query=Get-Content -LiteralPath (Join-Path $root 'client/powershell/Query-DevBridge.ps1') -Raw
$routes=@([regex]::Matches($native,'command\s*==\s*"([a-z_]+)"') | ForEach-Object {$_.Groups[1].Value} | Sort-Object -Unique)
$runnerList=[regex]::Match($runner,'(?s)\$script:SupportedCommands\s*=\s*@\((.*?)\)').Groups[1].Value
$queryList=[regex]::Match($query,'\[ValidateSet\(([^\)]*)\)\]').Groups[1].Value
foreach($list in @($runnerList,$queryList)) {
    $commands=@([regex]::Matches($list,"'([a-z_]+)'") | ForEach-Object {$_.Groups[1].Value} | Sort-Object -Unique)
    if($commands.Count -ne 83 -or $routes.Count -ne 83 -or
       @(Compare-Object $routes $commands).Count -ne 0) { throw 'Native and client command lists differ.' }
}
Write-Output 'PASS: 83 native routes match both PowerShell command lists.'
