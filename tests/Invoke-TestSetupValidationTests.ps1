$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$profiles = Get-Content (Join-Path $PSScriptRoot 'profiles/test-setup-profiles.json') -Raw | ConvertFrom-Json
if ($profiles.profile_version -ne 1) { throw 'Unexpected profile version.' }
$names = @('beginner','intermediate','advanced','archer','mage','utility')
foreach ($name in $names) {
    $profile = $profiles.profiles.$name
    if (-not $profile) { throw "Missing profile $name" }
    foreach ($attribute in @('hitpoints_max','hitpoints','mana_max','mana','strength','dexterity')) {
        if ($null -eq $profile.attributes.$attribute -or $profile.attributes.$attribute -lt 0) { throw "Invalid $name attribute $attribute" }
    }
    if ($profile.attributes.hitpoints -gt $profile.attributes.hitpoints_max -or $profile.attributes.mana -gt $profile.attributes.mana_max) {
        throw "Invalid current attribute in $name"
    }
    foreach ($property in $profile.talents.PSObject.Properties) {
        if ($property.Value.skill -lt 0 -or $property.Value.skill -gt 6 -or $property.Value.value -lt 0 -or $property.Value.value -gt 100) {
            throw "Invalid talent in $name"
        }
        if ($property.Name -in @('one_handed','two_handed','bow','crossbow') -and
            ($null -eq $property.Value.hit_chance -or $property.Value.hit_chance -lt 0 -or $property.Value.hit_chance -gt 100)) {
            throw "Invalid hit chance in $name"
        }
    }
}
$plugin = Get-Content (Join-Path $root 'src/Plugin.ipp') -Raw
$lifecycle = Get-Content (Join-Path $root 'src/Lifecycle.ipp') -Raw
if ($plugin -notmatch 'allowTestSetup = false' -or $plugin -notmatch 'command == "test_setup"') { throw 'Missing default-off dispatch.' }
foreach ($action in @('status','set_attribute','set_progression','set_talent','set_guild','give_item','remove_item','spawn_npc','move_npc','set_daedalus_int','set_daedalus_float','set_daedalus_string','restore')) {
    if ($lifecycle -notmatch ('action == "' + $action + '"')) { throw "Missing action $action" }
}
foreach ($marker in @('symbol->parent ||', 'only global Daedalus identifiers can be set', 'only matching non-const global Daedalus variables can be set')) {
    if (-not $lifecycle.Contains($marker)) { throw "Missing global symbol guard: $marker" }
}
foreach ($marker in @('amount_before','amount_after','item_addition_unconfirmed')) {
    if (-not $lifecycle.Contains($marker)) { throw "Missing item readback marker $marker" }
}
foreach ($marker in @('testSetupInvAmount','node->data->instanz == instanceId',
        'amount += std::max(0, node->data->amount)', 'testSetupRemoveItems',
        'player->RemoveFromInv(selected, take)', '!(node->data->flags & ITM_FLAG_ACTIVE)', 'item_equipped_conflict')) {
    if (-not $lifecycle.Contains($marker)) { throw "Missing multi-item inventory guard: $marker" }
}
foreach ($marker in @('element_index','array variables require an explicit element_index','symbol->GetValue(now, index)')) {
    if (-not $lifecycle.Contains($marker)) { throw "Missing indexed symbol validation: $marker" }
}
$script = Join-Path $root 'client/powershell/Invoke-DevBridgeTestProfile.ps1'
$tokens = $null; $errors = $null
[void][Management.Automation.Language.Parser]::ParseFile($script, [ref]$tokens, [ref]$errors)
if ($errors.Count) { throw "Profile script parse failed: $errors" }
Write-Output "Validated $($names.Count) test profiles and setup dispatch."
