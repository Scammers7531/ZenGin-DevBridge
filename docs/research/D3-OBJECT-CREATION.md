[🇵🇱 Polski](D3-OBJECT-CREATION.md) | [🇬🇧 English](D3-OBJECT-CREATION.en.md)

# D3: Tworzenie i usuwanie obiektów testowych (NPC, przedmioty)

Status: BADANIE, NOT IMPLEMENTED. `test_setup` nie tworzy ani nie usuwa obiektów świata (tylko czas, atrybuty bohatera, przedmioty w ekwipunku, symbole z allowlisty). Decyzja projektowa: nigdy nie usuwać istniejących elementów świata.

## Potwierdzone w nagłówkach
- `oCObjectFactory`: `CreateNpc(int)` @0x0076FD20, `CreateItem(int)` @0x0076FDE0 (argument: indeks instancji Daedalus).
- `oCSpawnManager`: `SpawnNpc(int, zSTRING const&, float)` @0x00778B20, `SpawnNpc(oCNpc*, zSTRING const&|zVEC3 const&, float)`, `InsertNpc(oCNpc*, zVEC3 const&)`, `CheckRemoveNpc(oCNpc*)`.
- `zCWorld`: `AddVob(zCVob*)`, `RemoveVob(zCVob*)`, `RemoveVobSubtree(zCVob*)`; `oCWorld::InsertVobInWorld(zCVob*)`.
- `zCObject::Release()` @0x0040C310 (licznik referencji silnika).

## Hipotezy (UNVERIFIED)
1. Bezpieczna ścieżka dla NPC to ta sama co skrypt `Wld_InsertNpc`: `SpawnNpc(instancja, waypoint, opóźnienie)`; menedżer spawnów zarządza dodaniem do świata i późniejszym usunięciem.
2. Ręczne `CreateNpc` + `AddVob` wymaga poprawnego `Init`, pozycji i rejestracji w listach AI. Błąd grozi uszkodzonym zapisem.
3. Usunięcie utworzonego przez nas NPC jest bezpieczne tylko przez ścieżkę zgodną z grą (`RemoveVob` + `Release` po stronie właściciela). Własność i licznik referencji do potwierdzenia.

## Architektura (gdy potwierdzona)
- Rejestr „obiektów należących do scenariusza": tylko wpisy utworzone przez DevBridge w tej sesji (handle + generacja świata). Usuwanie wyłącznie z rejestru; próba usunięcia obiektu spoza rejestru kończy się `object_not_owned`.
- Każdy wpis niesie generację świata; po zmianie świata rejestr jest czyszczony bez usuwania (obiekty zniknęły razem ze światem).
- Domyślnie wyłączone (`allow_test_setup` + osobny klucz, np. `allow_test_objects`); zdarzenia `testsetup.object_created/object_removed`; wpisy w ledgerze z `undo`.
- Brak tworzenia podczas dialogu/walki; limit liczby obiektów (np. 8).

## Wpływ na zapis
Utworzony NPC trafia do zapisu gry. Procedura: scenariusz kończy się `restore`, a zapis w testbedzie jest zawsze na kopii (slot testowy 10).

## Eksperyment dla agenta lokalnego (RT-D3)
Wymagania: testbed, slot testowy, `allow_test_setup:true`, narzędzie obserwacji `npc_search`.
1. Zapisz `npc_search` liczbę NPC (`total_npcs`) i `vob_search` liczbę obiektów.
2. Ręcznie w konsoli/Daedalus (skrypt testowy w modzie testbedu, nie w GO3): `Wld_InsertNpc(<instancja>, "<waypoint>")`. Zapisz: pojawił się NPC, `total_npcs` +1, nowy `vob_id`.
3. Zapisz stan, wczytaj zapis: czy NPC trwa; usuń go zgodnie z grą (`Npc_...`/`B_RemoveNpc` jeśli istnieje w skryptach) i sprawdź `total_npcs`.
4. Wynik określa, czy wystarczy `SpawnNpc` i czy usuwanie wymaga `RemoveVob`. Dopiero potem implementacja opt-in (zgoda opiekuna).
Oczekiwane dane: liczby przed/po, `vob_id`, zachowanie po wczytaniu, brak awarii.
