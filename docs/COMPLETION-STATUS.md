[🇵🇱 Polski](COMPLETION-STATUS.md) | [🇬🇧 English](COMPLETION-STATUS.en.md)

# Stan prac nad dokończeniem (gałąź `development/v1.0.0-completion-cloud`)

Dokument roboczy: aktualizowany po każdym większym etapie. Oznaczenia: IMPLEMENTED, INTEGRATED, BUILD PASS (MSVC x86 w Actions), UNIT PASS, CI PASS, RUNTIME REQUIRED (Gothic II), PARTIAL, BLOCKED, NOT IMPLEMENTED. Kompilacja nie dowodzi działania w grze.

Baza: `development/v1.0.0-cloud` zawiera wszystkie gałęzie v0.4.5 do v0.9.0 (sprawdzone `git merge-base --is-ancestor`). Komend API: 82 (v0.4.0: 79).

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

## Postęp (stan: patrz historia gałęzi; wszystkie punkty BUILD PASS i CI PASS dla ostatniego commita kodu, o ile nie zaznaczono inaczej)

Etykiety: I = IMPLEMENTED/INTEGRATED, B = BUILD PASS (MSVC x86 w Actions), U = UNIT PASS (testy przenośne w CI), R = RUNTIME REQUIRED. Żadna funkcja nie została sprawdzona w Gothicu II.

| Etap | Funkcja | Status | Gdzie |
|------|---------|--------|-------|
| A | Telemetria decyzji i skutków walki (`combat.telemetry`, zdarzenie `combat.action_outcome`, wyniki `hit_confirmed`, `animation_no_hit`, `block_*`, `hit_despite_evasion`, `interrupted`), każdy z polem `inference` | I, B, U (25), R | `src/combat/CombatTelemetry` |
| B | `player_state`: gildia, księga czarów, amunicja/tryb broni; `player_move` `direction:"keys"` i `expect_body_state` | I, B, U (BodyState), R | `Diagnostics.ipp` |
| C | `player_walk_to` z `route` (RouteTracker, bez teleportu, `route_off_route`/`route_stuck`, sonda terenu), klasyfikacja terenu i nachylenia | I, B, U (46), R | `src/navigation/RoutePlanner` |
| D | `script_trace` (hook `zCParser::DoStack`: liczniki, czas, tracepointy, stos), analizator zachowania NPC w `monitor` (bezruch, oscylacja, cykl stanów), dziennik: `journal_read` + zdarzenia obserwacji (istniały) | I, B, U (23 + 25), R | `src/script/ScriptTrace`, `src/gameplay/NpcBehavior` |
| E | `test_setup`: `remove_item`, `set_daedalus_int` (lista dozwolonych), `restore` (dziennik cofania) | I, B, R | `Lifecycle.ipp` |
| F | `visual_diagnostics`: światła, dźwięki, cząsteczki, odległość do kamery, materiały i tekstury siatek statycznych, budżet czasu skanu z kursorem | I, B, U (33), R | `src/visual/VisualFindings` |
| G | Sekwencje v2: parametry, powtórzenia, checkpointy i wznawianie, `cleanup_steps`, `AMBIGUOUS`, `failure_kind`, raport Markdown, 4 przykłady | I, CI (testy PowerShell), R | `Invoke-DevBridgeTestSequence.ps1` |
| H | Walidacja koperty żądania (IPC), katalog parametrów z generatora (`docs/api-command-params.json`) i schematy kopert, ostrzeżenia konfiguracji, `monitor` `performance` (klatka/RAM/CPU), narzędzie opóźnień | I, B, U (56 + 13 + 14), CI, R | `src/protocol`, `src/diagnostics`, `tools/` |
| I | Audyt kodu (patrz niżej), rozszerzona macierz RT (34 scenariusze), instrukcja lokalnego agenta | I (dokumentacja) | `docs/RUNTIME-MATRIX-COMPLETION.md`, `docs/LOCAL-AGENT-GUIDE.md` |

### Wyniki audytu (etap I)

- Warstwa przenośna: każda funkcja publiczna jest używana w pluginie lub w swojej jednostce; brak martwego kodu. Pliki `.ipp`: brak funkcji zdefiniowanych i nieużywanych.
- Cykle życia wskaźników: `PendingNpcInteraction` i `PendingVobInteraction` dereferencjonowały wskaźnik celu bez ponownego sprawdzenia, czy obiekt nadal istnieje w świecie; poprawione (uchwyt musi nadal wskazywać ten sam obiekt). Pozostałe operacje oczekujące (`PendingCombatController`, `PendingCombatAction`) już sprawdzały uchwyt; monitor wyszukuje cel po nazwie w każdym kroku; wskaźniki okna handlu są tylko porównywane.
- Zgodność wsteczna: 79 komend z v0.4.0 pozostaje w katalogu; nowe pola są opcjonalne; `check_command_catalog.py` pilnuje spójności katalogu, dyspozytora, możliwości, dokumentacji i klienta.
- Mutacje: wszystkie nowe operacje zmieniające stan mają osobne flagi konfiguracji (`allow_test_setup`, `allow_script_tracing`, `allow_player_control`, `allow_combat_control`), domyślnie wyłączone.
- Kandydat NIE jest wersją stabilną v1.0.0.

## Etap końcowy (audyt, walidacja lokalna, pakiet)

Szczegóły: [CLOUD-FINAL-HANDOVER.md](CLOUD-FINAL-HANDOVER.md). Audyt niezależny A1–A5 (0 P0; 21 poprawek), katalog 59 scenariuszy runtime i runner wzorcowy ([LOCAL-VALIDATION-PLAN.md](LOCAL-VALIDATION-PLAN.md)), badania blokerów `docs/research/D1…D5`, [analiza wydajności](PERFORMANCE-ANALYSIS.md), [szybki start agenta](AGENT-QUICKSTART.md), pakiet deweloperski z weryfikacją w CI. Wszystko po stronie gry: RUNTIME NOT RUN.

## Zablokowane lub niewykonane (z przyczyną i eksperymentem dla lokalnego agenta)

| Pozycja | Status | Przyczyna techniczna | Eksperyment |
|---------|--------|----------------------|-------------|
| Rzucanie czarów, gotowość magii (`ReadySpell`) | BLOCKED | `oCNpc::ReadySpell(int,int)` istnieje w nagłówkach, ale znaczenie drugiego argumentu i wpływ na księgę nie są udokumentowane; klawisze slotów czarów to zwykłe klawisze klawiatury, których nie ma wśród `GAME_*` w zinput; zgadywanie mogłoby zostawić księgę w niespójnym stanie | W kopii testowej: tymczasowa komenda deweloperska woła `ReadySpell(nr,0)` i `ReadySpell(nr,1)` dla znanej runy; odczyt `GetSelectedSpellNr`, `GetWeaponMode`, `book_active`; `UnreadySpell()`; następnie wstrzyknięcie `GAME_ACTION` przez N klatek i obserwacja `Spell_InCast`, `manaInvested`. Dopiero zgodny wynik uzasadnia `magic_ready`/`magic_cast` |
| Łuk i kusza: dobycie i strzał | BLOCKED | Istniejące `weapon_draw` używa `EV_DRAWWEAPON` dla wyposażonej broni; brak potwierdzenia, że wybiera tryb dystansowy; strzał wymaga trzymania `GAME_ACTION` w trybie celowania | Wyposaż łuk i strzały, `weapon_draw`, odczyt `ranged.weapon_mode`; wstrzyknięcie `GAME_ACTION` na 1 klatkę i odczyt zmiany liczby strzał oraz `combat.damage_resolved` |
| Pływanie, nurkowanie, wspinaczka, drabiny jako osobne akcje | PARTIAL | Obserwacja stanu ciała i sterowanie klawiszami istnieją (`player_move` `keys` z `expect_body_state`); osobne akcje nie wnoszą nic ponad to, a drabiny to `oCMobLadder` obsługiwane przez `vob_interact` | RT-V05-03 oraz RT-C-14 w wodzie i na drabinie |
| Drzwi, skrzynie, klucze, wytrychy, dźwignie, łóżka, stoły alchemiczne | PARTIAL | Bezpośrednie wywołanie `PickLock`/`Unlock` ominęłoby mechanikę gry (świadoma decyzja); ścieżka normalna: `lock_state`, `vob_interact`, dialogi | Sekwencja: `lock_state` → `vob_interact` → `lock_state`, porównanie stanu |
| Tworzenie i usuwanie NPC/obiektów testowych | BLOCKED | Wymaga potwierdzonej ścieżki wstawiania obiektów do świata (fabryka obiektów, `AddVob`, zewnętrzne `Wld_InsertNpc`); błąd uszkadza świat; brak możliwości sprawdzenia w chmurze | Na pustym świecie testowym: wstawić NPC przez zewnętrzną funkcję Daedalus przez `parser->CallFunc`, odczytać `npc_search`, usunąć; sprawdzić zapis gry |
| Punkty przerwania i obserwacje zmiennych (debugger) | NOT IMPLEMENTED (uzasadnione) | Wstrzymanie interpretera blokowałoby główny wątek gry; zamiast tego `script_trace` (statystyki, tracepointy ze stosem) i `monitor` Daedalus | RT-C-06: sprawdzić założenie, że argument `DoStack` to offset symbolu |
| Dostępność zasobów VDFS | BLOCKED | W nagłówkach jest `zFILE_VDFS::Exists(zSTRING const&)`, ale nazwa wizualizacji (`ORC.MDL`, `ITMI_GOLD.3DS`) różni się od nazw skompilowanych zasobów w archiwach (inne rozszerzenie, katalog `_compiled`); sprawdzenie dokładnej nazwy dałoby fałszywe „brak”. Mapowanie nie jest potwierdzone | Dla kilku widocznych wizualizacji skonstruować `zFILE_VDFS(nazwa)` i sprawdzić `Exists()` dla nazwy z `GetVisualName()` oraz wariantów skompilowanych (`.MRM`, `.MDL`, `-C`); po ustaleniu reguły dodać pole `resource_exists` |
| Ponowne planowanie trasy (klient i wtyczka) | IMPLEMENTED, U (21), CI, R | `-MaximumReplans` w `Invoke-DevBridgeRoute.ps1` (test z mockiem w CI) oraz `replan` w `player_walk_to` (portable `RouteSupervisor`, symulowane grafy) | RT-C-35, RT-C-36 |
| Follow, analiza eskorty, drzwi i drabiny w nawigacji | IMPLEMENTED, U (23 + 21), B, R | Drzwi i drabiny są wykrywane geometrycznie i zgłaszane (`route_blocked_by_passage`, `vob_interact`); wtyczka nie otwiera ich sama, by nie omijać mechaniki. Eskorta to obserwacja, bo bridge nie wydaje NPC poleceń | RT-C-37…40 |

## Komend API: 82 (v0.4.0: 79); ostatnia: `script_trace`.
