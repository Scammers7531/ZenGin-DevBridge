[🇵🇱 Polski](D3-OBJECT-CREATION.md) | [🇬🇧 English](D3-OBJECT-CREATION.en.md)

# D3: Creating and removing test objects (NPCs, items)

Status: RESEARCH, NOT IMPLEMENTED. `test_setup` neither creates nor removes world objects (only time, hero attributes, inventory items and allowlisted symbols). Design decision: never remove existing world elements.

## Confirmed in the headers
- `oCObjectFactory`: `CreateNpc(int)` @0x0076FD20, `CreateItem(int)` @0x0076FDE0 (argument: Daedalus instance index).
- `oCSpawnManager`: `SpawnNpc(int, zSTRING const&, float)` @0x00778B20, `SpawnNpc(oCNpc*, zSTRING const&|zVEC3 const&, float)`, `InsertNpc(oCNpc*, zVEC3 const&)`, `CheckRemoveNpc(oCNpc*)`.
- `zCWorld`: `AddVob(zCVob*)`, `RemoveVob(zCVob*)`, `RemoveVobSubtree(zCVob*)`; `oCWorld::InsertVobInWorld(zCVob*)`.
- `zCObject::Release()` @0x0040C310 (engine reference counter).

## Hypotheses (UNVERIFIED)
1. The safe NPC path is the one the script `Wld_InsertNpc` uses: `SpawnNpc(instance, waypoint, delay)`; the spawn manager handles adding to the world and later removal.
2. Manual `CreateNpc` + `AddVob` needs a correct `Init`, position and registration in the AI lists. A mistake risks a corrupt save.
3. Removing an NPC we created is safe only through the game-compatible path (`RemoveVob` + `Release` on the owner side). Ownership and reference counting need confirmation.

## Architecture (once confirmed)
- A registry of "scenario-owned objects": only entries created by DevBridge in this session (handle + world generation). Removal only from the registry; trying to remove an object outside it ends with `object_not_owned`.
- Every entry carries the world generation; after a world change the registry is cleared without removing anything (the objects vanished with the world).
- Off by default (`allow_test_setup` plus a separate key, for example `allow_test_objects`); events `testsetup.object_created/object_removed`; ledger entries with `undo`.
- No creation during dialogue/combat; a limit on object count (for example 8).

## Save impact
A created NPC is written to the save. Procedure: a scenario ends with `restore`, and the testbed save is always a copy (test slot 10).

## Experiment for the local agent (RT-D3)
Needs: the testbed, a test slot, `allow_test_setup:true`, `npc_search` for observation.
1. Record the NPC count from `npc_search` (`total_npcs`) and the object count from `vob_search`.
2. Manually via a Daedalus test script in the testbed mod (not GO3): `Wld_InsertNpc(<instance>, "<waypoint>")`. Record: the NPC appeared, `total_npcs` +1, a new `vob_id`.
3. Save, then load: does the NPC persist; remove it the game way (`Npc_...`/`B_RemoveNpc` if it exists in the scripts) and check `total_npcs`.
4. The result decides whether `SpawnNpc` suffices and whether removal needs `RemoveVob`. Only then an opt-in implementation (maintainer approval).
Expected data: before/after counts, `vob_id`, behaviour after loading, no crash.
