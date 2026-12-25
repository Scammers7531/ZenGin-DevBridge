[CmdletBinding()]
param()
# The package script must accept only a DLL whose build record matches the packaged sources.
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
. (Join-Path $root 'scripts/DevBridge.BuildRecord.ps1')
$hash = 'A' * 64
function New-Record { [pscustomobject]@{ build_record_version=1; plugin_version='1.2.3'; dll_sha256=$hash; native_sources_committed=$true
    native_inputs=[pscustomobject]@{ src='s1'; 'CMakeLists.txt'='c1' } } }
$inputs = [ordered]@{ src='s1'; 'CMakeLists.txt'='c1' }
if (Get-DevBridgeBuildRecordProblem (New-Record) $hash '1.2.3' $inputs) { throw 'A matching build record was refused.' }
$cases = [ordered]@{
    'another DLL' = { param($r) $r.dll_sha256 = 'B' * 64 }
    'another version' = { param($r) $r.plugin_version = '1.2.2' }
    'uncommitted sources' = { param($r) $r.native_sources_committed = $false }
    'a missing commit flag' = { param($r) $r.PSObject.Properties.Remove('native_sources_committed') }
    'sources changed after the build' = { param($r) $r.native_inputs.src = 's0' }
    'a missing input' = { param($r) $r.native_inputs.PSObject.Properties.Remove('src') }
    'an unknown format' = { param($r) $r.build_record_version = 2 }
}
foreach ($case in $cases.GetEnumerator()) {
    $record = New-Record
    & $case.Value $record
    if (-not (Get-DevBridgeBuildRecordProblem $record $hash '1.2.3' $inputs)) { throw "The package accepted $($case.Key)." }
}
"PASS: a build record is accepted, $($cases.Count) mismatches are refused"

# The record of the current checkout names existing objects for every native input.
$current = Get-DevBridgeNativeInputs $root 'HEAD'
if ($current.Count -ne $DevBridgeNativeInputs.Count -or @($current.Values | Where-Object { $_ -notmatch '^[0-9a-f]{40}$' }).Count) {
    throw 'Native inputs of the current revision are incomplete.'
}
'PASS: native inputs of the current revision are identified'

# Nothing about a release may come from a default value.
$parameters = (Get-Command (Join-Path $root 'tools/Package-Navigation.ps1')).Parameters
foreach ($name in @('Version','BaseZip','BaseSha256','Dll','DllSha256','BuildRecord','OutputZip')) {
    $mandatory = $parameters[$name].Attributes | Where-Object { $_ -is [Management.Automation.ParameterAttribute] -and $_.Mandatory }
    if (-not $mandatory) { throw "Package-Navigation.ps1 has a default for $name." }
}
'PASS: release values must be named explicitly'
