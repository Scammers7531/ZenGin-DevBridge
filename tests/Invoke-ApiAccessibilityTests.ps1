[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$catalog = Get-Content -LiteralPath (Join-Path $root 'docs/api-commands.json') -Raw | ConvertFrom-Json
$requests = Get-Content -LiteralPath (Join-Path $root 'docs/schemas/request.schema.json') -Raw | ConvertFrom-Json
$responses = Get-Content -LiteralPath (Join-Path $root 'docs/schemas/response.schema.json') -Raw | ConvertFrom-Json
if ($catalog.commands.Count -ne 85 -or $requests.oneOf.Count -ne 85 -or $responses.oneOf.Count -ne 86) {
    throw 'Catalog and schema command counts differ.'
}
for ($i=0; $i -lt $catalog.commands.Count; $i++) {
    $requestSchema = $requests.oneOf[$i] | ConvertTo-Json -Depth 40 -Compress
    $responseSchema = $responses.oneOf[$i] | ConvertTo-Json -Depth 40 -Compress
    $request = $catalog.commands[$i].example_request | ConvertTo-Json -Depth 30 -Compress
    $response = $catalog.commands[$i].example_response | ConvertTo-Json -Depth 30 -Compress
    if (-not (Test-Json -Json $request -Schema $requestSchema -ErrorAction SilentlyContinue)) {
        throw "Invalid request example: $($catalog.commands[$i].name)"
    }
    if (-not (Test-Json -Json $response -Schema $responseSchema -ErrorAction SilentlyContinue)) {
        throw "Invalid response example: $($catalog.commands[$i].name)"
    }
}
$setupSchema = $requests.oneOf | Where-Object { $_.properties.command.const -eq 'test_setup' } |
    ConvertTo-Json -Depth 40 -Compress
foreach ($bad in @(
    '{"id":"x","command":"test_setup","action":"set_daedalus_string","symbol":"X","value":2}',
    '{"id":"x","command":"test_setup","action":"set_daedalus_int","symbol":"X","value":false}',
    '{"id":"x","command":"test_setup","action":"set_time","hour":2}'
)) {
    if (Test-Json -Json $bad -Schema $setupSchema -ErrorAction SilentlyContinue) { throw "Accepted invalid request: $bad" }
}
foreach ($good in @(
    '{"id":"x","command":"test_setup","action":"set_progression","level":1}',
    '{"id":"x","command":"test_setup","action":"set_attribute","attribute":"strength","value":0}'
)) {
    if (-not (Test-Json -Json $good -Schema $setupSchema -ErrorAction SilentlyContinue)) { throw "Rejected valid request: $good" }
}
foreach ($bad in @(
    '{"id":"x","command":"test_setup","action":"set_attribute","attribute":"hitpoints","value":0}',
    '{"id":"x","command":"test_setup","action":"set_talent","talent":"smith","skill":1,"value":10,"hit_chance":20}'
)) {
    if (Test-Json -Json $bad -Schema $setupSchema -ErrorAction SilentlyContinue) { throw "Accepted invalid request: $bad" }
}
foreach ($case in @(
    @{name='resource_diagnostics';good='{"id":"x","command":"resource_diagnostics","names":["SWORD.3DS"]}';bad='{"id":"x","command":"resource_diagnostics","names":["../SWORD.3DS"]}'},
    @{name='visual_diagnostics';good='{"id":"x","command":"visual_diagnostics","mode":"scan"}';bad='{"id":"x","command":"visual_diagnostics"}'},
    @{name='monitor';good='{"id":"x","command":"monitor","action":"status"}';bad='{"id":"x","command":"monitor"}'}
)) {
    $schema = $requests.oneOf | Where-Object { $_.properties.command.const -eq $case.name } | ConvertTo-Json -Depth 40 -Compress
    if (-not (Test-Json -Json $case.good -Schema $schema -ErrorAction SilentlyContinue) -or
        (Test-Json -Json $case.bad -Schema $schema -ErrorAction SilentlyContinue)) { throw "Invalid conditional schema: $($case.name)" }
}
$navigateSchema = $requests.oneOf | Where-Object { $_.properties.command.const -eq 'player_navigate' } |
    ConvertTo-Json -Depth 40 -Compress
foreach ($bad in @(
    '{"id":"x","command":"player_navigate"}',
    '{"id":"x","command":"player_navigate","target":[1,2,3],"waypoint":"WP"}',
    '{"id":"x","command":"player_navigate","target":[1,2]}',
    '{"id":"x","command":"player_navigate","waypoint":"WP","protocol_version":2}'
)) {
    if (Test-Json -Json $bad -Schema $navigateSchema -ErrorAction SilentlyContinue) { throw "Accepted invalid request: $bad" }
}
$pingResponse = $responses.oneOf | Where-Object { $_.properties.command.const -eq 'ping' } |
    ConvertTo-Json -Depth 40 -Compress
if (Test-Json -Json '{"id":"x","command":"ping","protocol_version":1,"plugin_version":"0.8.0","ok":false}' -Schema $pingResponse -ErrorAction SilentlyContinue) {
    throw 'Error envelope without error details was accepted.'
}
if (-not (Test-Json -Json '{"id":"x","command":"unknown","protocol_version":1,"plugin_version":"0.8.0","ok":false,"error_code":"unknown_command","error":"unknown command"}' -Schema ($responses|ConvertTo-Json -Depth 100 -Compress) -ErrorAction SilentlyContinue)) {
    throw 'Unknown-command error envelope was rejected.'
}
Write-Output 'PASS: 85 request and response examples and negative setup cases.'
