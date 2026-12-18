[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateSet('beginner','intermediate','advanced','archer','mage','utility')][string]$Profile,
    [Parameter(Mandatory=$true)][string]$GameRoot,
    [switch]$AllowMutations
)

$ErrorActionPreference = 'Stop'
if (-not $AllowMutations) { throw 'Profile changes require -AllowMutations and allow_test_setup in the isolated game configuration.' }
$client = Join-Path $PSScriptRoot 'Query-DevBridge.ps1'
$profilesPath = Join-Path $PSScriptRoot '..\..\tests\profiles\test-setup-profiles.json'
$data = Get-Content -LiteralPath $profilesPath -Raw -Encoding UTF8 | ConvertFrom-Json
if ($data.profile_version -ne 1) { throw 'Unsupported profile version.' }
$selected = $data.profiles.$Profile
if (-not $selected) { throw 'Profile not found.' }

function Invoke-ProfileRequest([string]$Command, [hashtable]$Payload) {
    $argsJson = $Payload | ConvertTo-Json -Depth 8 -Compress
    $raw = & $client -GameRoot $GameRoot -Command $Command -PayloadJson $argsJson
    $exitCode = $LASTEXITCODE
    if ($exitCode -ne 0) { throw "Request $Command failed: $raw" }
    $result = $raw | ConvertFrom-Json
    if (-not $result.ok) { throw "Request $Command was not accepted." }
    return $result
}

$status = Invoke-ProfileRequest 'test_setup' @{ action = 'status' }
if (-not $status.test_setup_enabled) { throw 'Test setup is disabled.' }
if ($status.ledger_size -ne 0) { throw 'Restore or reload the test world before applying a profile.' }
$changes = [Collections.Generic.List[object]]::new()
try {
    foreach ($attribute in @('hitpoints_max','hitpoints','mana_max','mana','strength','dexterity')) {
        $result = Invoke-ProfileRequest 'test_setup' @{ action = 'set_attribute'; attribute = $attribute; value = $selected.attributes.$attribute }
        $changes.Add($result)
        if (-not $result.confirmed) { throw "Attribute $attribute was not confirmed." }
    }
    $progression = @{ action = 'set_progression' }
    foreach ($property in $selected.progression.PSObject.Properties) { $progression[$property.Name] = $property.Value }
    $result = Invoke-ProfileRequest 'test_setup' $progression
    $changes.Add($result)
    foreach ($property in $selected.progression.PSObject.Properties) {
        if ($result.after.($property.Name) -ne $property.Value) { throw "Progression $($property.Name) was not confirmed." }
    }
    foreach ($talent in $selected.talents.PSObject.Properties) {
        $payload = @{ action = 'set_talent'; talent = $talent.Name; skill = $talent.Value.skill; value = $talent.Value.value }
        if ($null -ne $talent.Value.hit_chance) { $payload.hit_chance = $talent.Value.hit_chance }
        $result = Invoke-ProfileRequest 'test_setup' $payload
        $changes.Add($result)
        if (-not $result.confirmed) { throw "Talent $($talent.Name) was not confirmed." }
        if ($payload.ContainsKey('hit_chance') -and $result.after.hit_chance -ne $payload.hit_chance) {
            throw "Hit chance $($talent.Name) was not confirmed."
        }
    }
    $observed = Invoke-ProfileRequest 'player_state' @{}
    [pscustomobject]@{ profile = $Profile; changes = @($changes); observed_progression = $observed.progression }
} catch {
    $failure = $_
    try { $null = Invoke-ProfileRequest 'test_setup' @{ action = 'restore' } }
    catch { Write-Warning "Automatic restore failed: $_. Reload the isolated test save." }
    throw $failure
}
