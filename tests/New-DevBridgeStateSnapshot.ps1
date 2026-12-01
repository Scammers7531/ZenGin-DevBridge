[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$GameRoot,
    [Parameter(Mandatory=$true)][string]$OutputPath,
    [string[]]$NpcNames = @(),
    [string[]]$VobNames = @(),
    [string[]]$MoverNames = @(),
    [string[]]$DaedalusSymbols = @(),
    [ValidateRange(1,120)][int]$TimeoutSeconds = 15,
    [string]$ClientScript = (Join-Path $PSScriptRoot '..\client\powershell\Query-DevBridge.ps1')
)

$ErrorActionPreference = 'Stop'
$GameRoot = [IO.Path]::GetFullPath($GameRoot)
$ClientScript = [IO.Path]::GetFullPath($ClientScript)
if (-not (Test-Path -LiteralPath $ClientScript -PathType Leaf)) { throw "Client script not found: $ClientScript" }
$powerShell = (Get-Command pwsh -ErrorAction Stop).Source

function Invoke-Bridge([string]$Command, [string]$PayloadJson = '', [string]$Name = '') {
    $psi = [Diagnostics.ProcessStartInfo]::new($powerShell)
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $arguments = @('-NoProfile','-File',$ClientScript,'-GameRoot',$GameRoot,'-Command',$Command,'-TimeoutSeconds',"$TimeoutSeconds")
    if ($PayloadJson) { $arguments += @('-PayloadJson',$PayloadJson) }
    if ($Name) { $arguments += @('-Name',$Name) }
    foreach ($argument in $arguments) { [void]$psi.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $psi
    [void]$process.Start()
    $stdout = $process.StandardOutput.ReadToEndAsync()
    $stderr = $process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(($TimeoutSeconds + 8) * 1000)) {
        $process.Kill($true)
        return @{ available=$false; reason='client subprocess timed out'; client_exit_code=$null }
    }
    try {
        $response = $stdout.Result | ConvertFrom-Json -AsHashtable
        if ($process.ExitCode -ne 0 -or -not $response.ok) {
            return @{ available=$false; reason=($response.error_code ?? $response.error ?? $stderr.Result); response=$response }
        }
        return $response
    } catch {
        return @{ available=$false; reason="client returned no valid JSON: $($stderr.Result)"; client_exit_code=$process.ExitCode }
    }
}

function Read-Paged([string]$Command, [string]$Collection, [int]$PageSize, [hashtable]$Extra = @{}) {
    $all = [System.Collections.Generic.List[object]]::new()
    $offset = 0
    $total = $null
    do {
        $payload = @{ offset=$offset; limit=$PageSize }
        foreach ($key in $Extra.Keys) { $payload[$key] = $Extra[$key] }
        $response = Invoke-Bridge $Command (ConvertTo-Json -InputObject $payload -Compress -Depth 16)
        if (-not $response.ok) { return @{ available=$false; reason=$response.reason; response=$response.response } }
        if ($response.available -eq $false) { return @{ available=$false; reason=$response.reason; response=$response } }
        if (-not $response.ContainsKey('total') -or -not $response.ContainsKey($Collection)) {
            return @{ available=$false; reason='paged API response is missing total or collection fields'; response=$response }
        }
        $rows = @($response[$Collection])
        foreach ($row in $rows) { $all.Add($row) }
        $total = [int]$response.total
        $offset += $rows.Count
        if ($rows.Count -eq 0 -and $offset -lt $total) { return @{ available=$false; reason='paged API returned no rows before reaching total' } }
    } while ($offset -lt $total)
    return @{ available=$true; total=$all.Count; items=@($all) }
}

$ping = Invoke-Bridge 'ping'
$game = Invoke-Bridge 'game_state'
$player = Invoke-Bridge 'player_state'
$inventory = Read-Paged 'inventory_list' 'items' 100
$journal = Read-Paged 'journal_read' 'topics' 64 @{ section='all' }
$worldName = $null
if ($game.ok -and $game.world_name) { $worldName = $game.world_name }

$npcs = [ordered]@{}
foreach ($name in $NpcNames) { $npcs[$name] = Invoke-Bridge 'npc_inspect' '' $name }
$vobs = [ordered]@{}
foreach ($name in $VobNames) { $vobs[$name] = Invoke-Bridge 'vob' '' $name }
$movers = [ordered]@{}
foreach ($name in $MoverNames) { $movers[$name] = Invoke-Bridge 'mover_inspect' '' $name }
$symbols = [ordered]@{}
foreach ($name in $DaedalusSymbols) {
    $payload = @{ symbol=$name; count=16; start_index=0 } | ConvertTo-Json -Compress
    $symbols[$name] = Invoke-Bridge 'daedalus_read' $payload
}

if ($inventory.available) {
    $inventory.items = @($inventory.items | Sort-Object { "{0:D10}:{1}" -f $_.instance_id, $_.instance })
}
if ($journal.available) {
    $journal.items = @($journal.items | Sort-Object { "{0}:{1}" -f $_.section, $_.title })
}

$snapshot = [ordered]@{
    schema_version = 1
    captured_at_utc = [DateTime]::UtcNow.ToString('o')
    plugin_version = if ($ping.ok) { $ping.plugin_version } else { $null }
    protocol_version = if ($ping.ok) { $ping.protocol_version } else { $null }
    world = @{ available=($game.ok -and $game.world_ready); name=$worldName }
    game_state = $game
    player = $player
    npcs = $npcs
    inventory = $inventory
    daedalus = $symbols
    journal = $journal
    vobs = $vobs
    movers = $movers
}

$resolvedOutput = [IO.Path]::GetFullPath($OutputPath)
$parent = Split-Path -Parent $resolvedOutput
if ($parent -and -not (Test-Path -LiteralPath $parent -PathType Container)) { [void][IO.Directory]::CreateDirectory($parent) }
[IO.File]::WriteAllText($resolvedOutput, ($snapshot | ConvertTo-Json -Depth 50), [Text.UTF8Encoding]::new($false))
Write-Output "Snapshot written: $resolvedOutput"
