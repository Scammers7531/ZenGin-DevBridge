[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [Parameter(Mandatory)][ValidateSet('npc','player')][string]$Side,
    [Parameter(Mandatory)][int]$RowIndex,
    [Parameter(Mandatory)][int]$InstanceId,
    [switch]$AllowMutations,
    [switch]$Commit
)

$ErrorActionPreference = 'Stop'
if (-not $AllowMutations) { throw 'Use -AllowMutations only in an isolated testbed with an open trade.' }
if ($RowIndex -lt 0 -or $InstanceId -lt 0) { throw 'Invalid item selection.' }
& (Join-Path $PSScriptRoot '../scripts/Assert-DevBridgeDiskSpace.ps1') -Path @($GameRoot) -Operation 'runtime test'
$client = Join-Path $PSScriptRoot '../client/powershell/Query-DevBridge.ps1'
function Invoke-TradeRequest([string]$Command, [hashtable]$Payload = @{}) {
    $response = (& $client -GameRoot $GameRoot -Command $Command -PayloadJson ($Payload | ConvertTo-Json -Compress) -TimeoutSeconds 30) | ConvertFrom-Json
    if (-not $response.ok) { throw "$Command failed: $($response.error_code) $($response.error)" }
    return $response
}
$state = Invoke-TradeRequest trade_state
if (-not $state.active -or $state.pending_transaction) { throw 'An active trade without a pending transfer is required.' }
$rows = Invoke-TradeRequest trade_items @{ side = $Side; offset = $RowIndex; limit = 1 }
$row = $rows.items | Select-Object -First 1
if (-not $row -or $row.instance_id -ne $InstanceId -or $row.row_index -ne $RowIndex) { throw 'Trade row changed.' }
$staged = Invoke-TradeRequest trade_transfer @{ side = $Side; row_index = $RowIndex; instance_id = $InstanceId; name_id = $row.name_id; amount = 1 }
try {
    if (-not $staged.pending_confirmation -or $staged.player_item_count_before -eq $staged.player_item_count_after_transfer) {
        throw 'Transfer did not change inventory.'
    }
    if ($Commit) {
        $result = Invoke-TradeRequest trade_commit
        if (-not $result.transaction_confirmed) { throw 'Commit was not confirmed.' }
    } else {
        $result = Invoke-TradeRequest trade_cancel
        if (-not $result.rollback_confirmed -or -not $result.input_released) { throw 'Rollback or input release was not confirmed.' }
    }
    $result
} finally {
    # Never reverse an unknown state automatically after a failed commit.
    if (-not $result) {
        Write-Warning 'Inspect trade_state and inventory before retrying.'
    }
}
