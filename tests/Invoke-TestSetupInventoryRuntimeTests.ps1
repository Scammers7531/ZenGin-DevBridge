[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$AllowMutations
)

$ErrorActionPreference = 'Stop'
if (-not $AllowMutations) { throw 'Use -AllowMutations only with an isolated testbed.' }
& (Join-Path $PSScriptRoot '../scripts/Assert-DevBridgeDiskSpace.ps1') -Path @($GameRoot) -Operation 'runtime test'
$client = Join-Path $PSScriptRoot '../client/powershell/Query-DevBridge.ps1'
function Invoke-SetupTestRequest([string]$Command, [hashtable]$Payload) {
    $raw = & $client -GameRoot $GameRoot -Command $Command -PayloadJson ($Payload | ConvertTo-Json -Compress) -TimeoutSeconds 30
    $response = $raw | ConvertFrom-Json
    if (-not $response.ok) { throw "$Command failed: $($response.error_code) $($response.error)" }
    return $response
}
function Get-TestItemCount([string]$Instance) {
    $total = 0
    $offset = 0
    do {
        $page = Invoke-SetupTestRequest inventory_list @{ limit = 100; offset = $offset }
        foreach ($item in $page.items) {
            if ($item.instance -eq $Instance) { $total += [int]$item.amount }
        }
        $offset += $page.items.Count
    } while ($offset -lt $page.total -and $page.items.Count -gt 0)
    return $total
}
$status = Invoke-SetupTestRequest test_setup @{ action = 'status' }
if (-not $status.test_setup_enabled -or $status.ledger_size -ne 0) {
    throw 'Test setup must be enabled with an empty ledger.'
}
$instance = 'ITMW_1H_VLK_DAGGER'
$before = Get-TestItemCount $instance
try {
    $null = Invoke-SetupTestRequest test_setup @{ action = 'give_item'; instance = $instance; amount = 1 }
    $null = Invoke-SetupTestRequest test_setup @{ action = 'give_item'; instance = $instance; amount = 1 }
    if ((Get-TestItemCount $instance) -ne $before + 2) { throw 'Duplicate item count mismatch.' }
    $null = Invoke-SetupTestRequest test_setup @{ action = 'remove_item'; instance = $instance; amount = 2 }
    if ((Get-TestItemCount $instance) -ne $before) { throw 'Removal count mismatch.' }
    $undo = Invoke-SetupTestRequest test_setup @{ action = 'restore' }
    $status = Invoke-SetupTestRequest test_setup @{ action = 'status' }
    if ($undo.not_restored_setup_ids.Count -or $status.ledger_size -ne 0 -or
        (Get-TestItemCount $instance) -ne $before) { throw 'Inventory restoration mismatch.' }
    # The isolated baseline used for this test has the dagger equipped.
    $raw = & $client -GameRoot $GameRoot -Command test_setup -PayloadJson (
        @{ action = 'remove_item'; instance = $instance; amount = $before } | ConvertTo-Json -Compress
    ) -TimeoutSeconds 30
    $guard = $raw | ConvertFrom-Json
    if ($guard.ok -or $guard.error_code -ne 'item_equipped_conflict' -or
        (Get-TestItemCount $instance) -ne $before) { throw 'Equipped item guard mismatch.' }
    Write-Output 'PASS: duplicate inventory, removal and restoration.'
} finally {
    try { $null = Invoke-SetupTestRequest test_setup @{ action = 'restore' } }
    catch { Write-Warning 'Restoration failed. Reload the isolated baseline save.' }
}
