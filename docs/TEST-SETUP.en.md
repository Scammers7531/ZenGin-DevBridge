[🇵🇱 Polski](TEST-SETUP.md) | [🇬🇧 English](TEST-SETUP.en.md)

# Test scenario setup

`test_setup` counts all copies of an instance, including non-stackable items. Undo checks the total before removing items.

`spawn_npc` requires the name of a constant NPC instance definition. A `C_NPC` variable holding a reference is not a definition and is rejected. Inspect its metadata with `daedalus_read`.

`test_setup` changes the state of an isolated testbed. It is disabled by default. Set `allow_test_setup:true` in the local `ZenGinDevBridge.config.json` and restart the game. Keep this option disabled in normal installations. `ping` reports availability in capabilities.

Requests retain protocol 1. Examples

```json
{"command":"test_setup","action":"status"}
{"command":"test_setup","action":"set_attribute","attribute":"hitpoints","value":80}
{"command":"test_setup","action":"set_talent","talent":"sneak","skill":1,"value":1}
{"command":"test_setup","action":"set_progression","level":10,"experience_points":27500,"experience_points_next_level":33000,"learn_points":10}
{"command":"test_setup","action":"give_item","instance":"ITMI_GOLD","amount":10}
{"command":"test_setup","action":"remove_item","instance":"ITMI_GOLD","amount":10}
{"command":"test_setup","action":"spawn_npc","instance":"<NPC_INSTANCE>","waypoint":"<WAYPOINT>","confirm_spawn":true}
{"command":"test_setup","action":"move_npc","vob_id":"<NPC_VOB_ID>","waypoint":"<WAYPOINT>","confirm_move":true}
{"command":"test_setup","action":"restore"}
```

`set_attribute` supports hitpoints, hitpoints_max, mana, mana_max, strength and dexterity. Set maxima before current values. `set_talent` supports one_handed, two_handed, bow, crossbow, sneak, picklock, smith, alchemy, mage, pickpocket, runes, acrobat, firemaster, regenerate and take_animal_trophy. `skill` ranges from 0 to 6 and `value` from 0 to 100. Setting values does not reproduce teacher dialogue. `set_progression` accepts the fields shown above and retains omitted values.

For one_handed, two_handed, bow and crossbow, optional `hit_chance` (0–100) sets the engine's separate percentage value. `player_state` reads it in the corresponding talent entry. `restore` also restores this value. Combat profiles set it explicitly.

Item restoration checks the current quantity and the operation result. If the quantity changed since the entry was recorded, the operation is skipped and reported as not restored. Restoration creates a new item of the same kind.

`set_time` accepts hour, minute and optionally day. `set_daedalus_int` accepts symbol and value. The symbol must be in the local `test_setup_symbols` list and be an integer variable without const or classvar flags. Array elements require an explicit element_index (0–4095, within the symbol bounds). Restore returns the same element to its previous value. `spawn_npc` requires a C_NPC instance, an existing WayNet waypoint and explicit confirmation. The engine may queue the spawn.

`move_npc` clears the message queue of the given NPC and sends it to a waypoint with ordinary engine movement. It supports follow and avoidance tests. The response confirms only that the order was submitted, so read the distance covered through `npc_search`. The NPC routine can interrupt the walk. Undoing it requires loading a save.

The smithing talent and unlocking a particular recipe are separate states. In an isolated anvil test, after setting the talent, read `PLAYER_TALENT_SMITH` and set the appropriate index if the symbol is explicitly allowed in the local configuration. This example uses index 0 from ordinary sword validation

```json
{"command":"daedalus_read","symbol":"PLAYER_TALENT_SMITH","count":13}
{"command":"test_setup","action":"set_daedalus_int","symbol":"PLAYER_TALENT_SMITH","element_index":0,"value":1}
```

Recipe selection also requires the appropriate materials and tools. Check inventory after the dialogue ends. Restore settings after the trial and reload the baseline save if gameplay changed items.

The response includes a ledger ID and observed values. `restore` reverses eligible entries newest first, removes restored entries from the ledger, skips entries from another world and reports irreversible entries. It cannot undo NPC spawning or subsequent gameplay. After such changes, reload the baseline save and restart the game to clear the ledger. The ledger holds 128 entries. When it is full, the plugin (since version 0.9.5) drops entries of a world that has since been reloaded; if there are none, it rejects further changes. Item changes apply to instances, and restoring a removed item creates a new object.

`give_item` returns `item_addition_unconfirmed` when the inventory readback does not confirm the requested quantity. The response includes `amount_before`, `amount_after` and `confirmed`. An unconfirmed entry may require reloading the baseline save.

When the engine applies only a part of a change, for example removes one of two stacks, the response has `ok:false`, `state:"uncertain"` and `requires_baseline_restore:true`. Further changes then return `setup_state_uncertain` until you load the baseline save. The `status` action still works, and `restore` reverses only the remaining, certain entries.

For a single item previously absent from the inventory, the API may retry insertion through the engine object. `insertion_fallback_used` indicates that this path was used.

## Other characters and weather (v1.1.0)

`set_attribute`, `set_guild`, `give_item` and `remove_item` accept a `vob_id` from `npc_search`. Without it they change the hero. `set_attitude` sets the attitude of a character towards the hero, and `remove_npc` removes it from the world. Removal requires `confirm_remove:true`, invalidates the handle and cannot be undone. `restore` also undoes the other changes of other characters.

`give_item` with the `vob_id` of a chest from `vob_search` prepares its contents. The lock stays closed, and `restore` takes the added items out.

`set_weather` with `rain` or `clear` changes the weather. The effect appears gradually and `game_state.weather` reports it. When the `skyEffects` option in `Gothic.ini` is 0, the action returns `weather_unavailable`. `set_talent` also knows `foreign_language` and `wisp_detector`.

```json
{"command":"test_setup","action":"give_item","instance":"ITMI_GOLD","amount":10,"vob_id":"<NPC_VOB_ID>"}
{"command":"test_setup","action":"set_attitude","attitude":"angry","vob_id":"<NPC_VOB_ID>"}
{"command":"test_setup","action":"remove_npc","vob_id":"<NPC_VOB_ID>","confirm_remove":true}
{"command":"test_setup","action":"set_weather","weather":"rain"}
```

## Profiles

The beginner, intermediate, advanced, archer, mage and utility profiles are in `tests/profiles/test-setup-profiles.json`. These are example test values. The script requires an empty ledger and explicit `-AllowMutations`. It reads `player_state` after applying the profile and attempts to undo entries on failure. Profiles do not select equipment or teach through dialogue.

```powershell
& .\client\powershell\Invoke-DevBridgeTestProfile.ps1 -GameRoot $gameRoot -Profile utility -AllowMutations
```

Add items with `give_item`, and select equipment through `inventory_list` and `inventory_equip` after separately enabling `allow_world_interactions`. Confirm the state with a subsequent read. Natural learning and crafting require the appropriate dialogue and world objects.
Item removal counts all copies of an instance. The engine protects active equipment. If there are insufficient unequipped copies, the operation returns `item_equipped_conflict` before changing inventory. Unequip the item before retrying.


`remove_item` removes up to the requested amount from an available stack in one engine operation. Non-stackable items are still checked individually.
