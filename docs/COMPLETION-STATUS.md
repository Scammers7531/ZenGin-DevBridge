[🇵🇱 Polski](COMPLETION-STATUS.md) | [🇬🇧 English](COMPLETION-STATUS.en.md)

# Stan prac nad dokończeniem (gałąź `development/v1.0.0-completion-cloud`)

Dokument roboczy: aktualizowany po każdym większym etapie. Oznaczenia: IMPLEMENTED, INTEGRATED, BUILD PASS (MSVC x86 w Actions), UNIT PASS, CI PASS, RUNTIME REQUIRED (Gothic II), PARTIAL, BLOCKED, NOT IMPLEMENTED. Kompilacja nie dowodzi działania w grze.

Baza: `development/v1.0.0-cloud` zawiera wszystkie gałęzie v0.4.5 do v0.9.0 (sprawdzone `git merge-base --is-ancestor`). Komend API: 81 (v0.4.0: 79).

## Audyt początkowy (wg etapów)

| Etap | Zaimplementowane i podłączone | Częściowe | Tylko dokumentacja / brak | Uwagi |
|------|-------------------------------|-----------|---------------------------|-------|
| A walka | `CombatControllerCore`, `CombatTactics` podłączone do `combat_engage` (opt-in `tactics:"adaptive"`): unik, odskok, ruch boczny, kombinacje, kontratak, zmiana celu, deadlock | fazy ataku przeciwnika z klasyfikacji ruchu, telemetria decyzji | telemetria skutku bloku/uniku, ocena zagrożenia wielu przeciwników, profile 1H/2H poza klasą broni | RUNTIME REQUIRED |
| B mechaniki | `body_state`, `progression`, `player_move` skok/skradanie | statystyki talentów/magii/dystansowej tylko odczyt | pływanie, wspinaczka, łuk/kusza, magia, drzwi/skrzynie/klucze/wytrychy jako akcje, nauka, rzemiosło | wytrychy: tylko normalna mechanika |
| C nawigacja | `RoutePlanner` (Dijkstra, alternatywy), `waynet_route` opt-in | `RouteTracker` tylko w testach | ponowne planowanie w kliencie, przeszkody, drzwi, drabiny, follow/escort | |
| D skrypty/fabuła | `npc_inspect` informacje dialogowe, `monitor` Daedalus | monitor skalarny | historia zmian, dziennik, rutyny NPC, wywołania funkcji | |
| E test_setup | `set_time`, `set_attribute`, `give_item`, rejestr | | usuwanie przedmiotów, zmienne Daedalus, tworzenie NPC/obiektów, cofanie | |
| F wizualne | `visual_diagnostics` inspect/scan | model, animacje | światła, cząsteczki, dźwięki, VDFS, kamera, budżet czasowy | |
| G automatyzacja | runner v1, porównanie wyników, testy PowerShell w CI | | schemat v2, powtarzanie, checkpointy | |
| H API | katalog nazw i kontrola spójności | | schematy JSON, efekty uboczne, odporność IPC, benchmarki | |
| I kandydat | | | audyt, artefakt, instrukcja lokalnego agenta | |

## Postęp

Sekcja uzupełniana poniżej po każdym checkpointcie.
