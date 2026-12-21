$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$source = Get-Content (Join-Path $root 'src/Lifecycle.ipp') -Raw
$start = $source.IndexOf('json inventoryActionResponse(')
$end = $source.IndexOf('json tradeStateResponse()', $start)
if ($start -lt 0 -or $end -lt 0) { throw 'Inventory handler not found.' }
$handler = $source.Substring($start, $end - $start)
$guard = $handler.IndexOf('fail("ambiguous_inventory_item"')
$send = $handler.IndexOf('oCMsgManipulate::EV_DROPVOB')
if ($guard -lt 0 -or $send -le $guard) { throw 'Duplicate guard must precede the drop message.' }
foreach ($marker in @('command == "item_drop"', 'scan->data->instanz == instanceId', '++matches > 1', 'count < 4096', 'fail("inventory_scan_limit"')) {
    if (-not $handler.Contains($marker)) { throw "Missing inventory safety check: $marker" }
}
Write-Host 'Item drop safety source contract passed.'
