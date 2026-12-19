[CmdletBinding()]
param([Parameter(Mandatory)][string]$GameRoot)

$ErrorActionPreference = 'Stop'
$client = Join-Path $PSScriptRoot '../client/powershell/Query-DevBridge.ps1'
function Invoke-NpcQuery([string]$Command, [hashtable]$Payload) {
    (& $client -GameRoot $GameRoot -Command $Command -PayloadJson ($Payload | ConvertTo-Json -Compress) -TimeoutSeconds 30) | ConvertFrom-Json
}
$search = Invoke-NpcQuery npc_search @{ limit = 10 }
$npc = $search.results | Where-Object { $_.name -and $_.vob_id } | Select-Object -First 1
if (-not $npc) { throw 'No named NPC available in the loaded world.' }
$byName = Invoke-NpcQuery npc_inspect @{ name = $npc.name }
$byHandle = Invoke-NpcQuery npc_inspect @{ vob_id = $npc.vob_id }
$both = Invoke-NpcQuery npc_inspect @{ name = $npc.name; vob_id = 'invalid-handle' }
$invalid = Invoke-NpcQuery npc_inspect @{ name = 123; vob_id = $npc.vob_id }
if (-not $byName.ok -or -not $byHandle.ok -or -not $both.ok -or
    $byName.vob_id -ne $both.vob_id -or $byHandle.vob_id -ne $npc.vob_id -or
    $invalid.ok -or $invalid.error_code -ne 'invalid_request') {
    throw 'NPC selector compatibility mismatch.'
}
Write-Output 'PASS: name precedence, handle lookup and invalid name rejection.'
