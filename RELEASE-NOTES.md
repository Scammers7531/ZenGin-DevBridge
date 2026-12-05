[🇵🇱 Polski](#polski-v040) | [🇬🇧 English](#english-v040)

<a id="polski-v040"></a>
# ZenGin DevBridge v0.4.0 — kandydat lokalny

**Nieopublikowany kandydat · Windows x86 · protokół 1 · 79 komend API**

## Zakres zmian

- Zachowano wszystkie 57 komend v0.3.0 i dodano 22 nowe: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search` i `trigger_inspect`.
- Dodano lokalny, ograniczony runner sekwencji testowych oraz cztery uniwersalne fixtures. Mutujące sekwencje wymagają `-AllowMutations`, nie można automatycznie ponawiać ich kroków, a asercje i warunki rozróżniają błąd testowanej funkcji od problemu transportu.
- Dodano `Invoke-DevBridgeRoute.ps1`, który łączy trasę WayNetu z kolejnymi próbami `player_walk_to`, oraz pasywny `Watch-DevBridgeSession.ps1` do obserwacji wskazanego procesu i znacznika pluginu.
- Bufor zdarzeń raportuje teraz hook `oCNpc::OnDamage`, próby i wyniki wejść bojowych oraz próbkowane zmiany ekwipunku i wyposażenia. Pojemność wynosi 32–2048 wpisów, domyślnie 256.
- Nowe operacje zmieniające stan są chronione przez domyślnie wyłączone `allow_combat_control` lub istniejące `allow_world_interactions`.

## Weryfikacja

- Aktualny lokalny kandydat x86 Release: build `57170021`, SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. Wyników starszych DLL nie przypisuje się temu SHA.
- Na tej samej dokładnej DLL test equipment-change.pl.json przeszedł 7/7 w 15 371 ms, potwierdzając equip/draw/sheath/unequip i stan końcowy. Lokalna sekwencja drop/pickup przeszła 5/5 w 12 997 ms: jeden sztylet został zrzucony (ekwipunek 1→0), odnaleziony jako VOb w2-v2 w odległości 107,300 i podniesiony (0→1), co potwierdził odczyt ekwipunku. Wyszukiwanie zwróciło właściwy przedmiot, ale skan ucięto po 22 144 z 23 695 węzłów; nie potwierdza pełnego skanu świata. Wszystkie 60 zapisów zachowały SHA-256, nie wykonano zapisu. Nie zmieniono DLL ani komend API.
- Na tej dokładnej DLL rzeczywista sekwencja handlu Orlanem przeszła 23/23 kroki w 58 547 ms. Sprzedaż sztyletu została zatwierdzona (ekwipunek 1→0, złoto 0→1), następnie zatwierdzono kupno jednej strzały (zapas NPC 21→20, ekwipunek 0→1, złoto 1→0); `trade.transaction_confirmed`, końcowy odczyt jednej strzały oraz ping potwierdziły wynik. Zapis `slot10` i wszystkie 60 istniejących zapisów pozostały bez zmian. Do ustawienia odległości od Orlana użyto `oCNpc::BeamTo` (18 512,807 jednostki); rozmowa i transakcje przeszły normalną ścieżką gry. To nie jest dowód sprzedaży/kupna na każdej konfiguracji handlarza.
- Na dokładnej DLL `57170021` rzeczywista trasa Gothica `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01` zakończyła się 4/4 segmentami. Po zmianie klienta tę trasę uruchomiono bez nadpisywania `DurationMs`: 3 583,468 jednostki ruchu, 38 059 ms, ostatni odcinek 10 940 ms, HP40/40, wszystkie wejścia zwolnione. Wcześniejsza próba z 8 000 ms na tej samej trasie zatrzymała się na ostatnim segmencie po `movement_timeout`, z dystansem 514,589 do celu; przy 15 000 ms pierwszy kontrolny przebieg końcowy odcinek trwał 11 022 ms. Automatyczna walidacja helpera przeszła 7/7. Filtrowanie eventów, overflow capacity32 (7 utraconych, 32 zachowane), wyszukanie 130 triggerów/2 moverów, inspekcja Xardasa i pasywne inspekcje triggerów/movera działały. Nie aktywowano triggera/movera ani nie potwierdzono przejścia AI. Jest to zakres bieżących wyników; poniższe transakcje, CodeMaster i pozostałe runtime przypisane są jawnie do wcześniejszych buildów `8D79A7F7` lub `6DAC53FE`.
- Na wcześniejszym buildzie `8D79A7F7` pasywna inspekcja CodeMastera w Gothicu zwróciła trzy skonfigurowane przełączniki z rozwiązanymi referencjami VObów, licznik aktywacji 0, prawidłowy filtr zdarzeń i overflow 7 wpisów przy pojemności 32. Nie uruchomiono triggera ani movera. Sekwencja handlu Orlana na tym samym SHA przeszła 23/23 w 55 243 ms: sprzedaż sztyletu zmieniła ekwipunek 1→0 i złoto 0→1, a zakup strzały zapas NPC 21→20, ekwipunek 0→1 i złoto 1→0; zdarzenie transakcji oraz kolejny ping potwierdziły wynik. Pozostałe poniższe wyniki runtime dotyczą builda `6DAC53FE` i nie są przypisywane aktualnemu SHA.
- Rzeczywisty runtime B/F na slocie 10: sekwencja z Orlanem PASS 23/23 (69,111 ms); sprzedaż sztyletu zatwierdzona (ekwipunek 1→0, złoto 0→1), zakup strzały zatwierdzony (stan NPC 21→20, gracz 0→1, złoto 1→0). `dialogue_advance` przetworzył 1 klatkę AI, zwolnił wejście i potwierdził zmianę tekstu. Oddzielne przebiegi na tej DLL potwierdziły `item_drop`/`item_pickup` 1→0→1 i cykl equip/draw/sheath/unequip 7/7. Zapisów gry nie zmieniono.
- Rzeczywisty runtime E: trasa WayNet 18/18 do touchplate’u, zwykła interakcja `GAME_ACTION`, potwierdzony switch 0/0→1/1 i pełna droga powiązanego movera `closed`→`open`, keyframe 0→1. Zarejestrowano `world.mover_callback`; `world.trigger_callback` nie wystąpił w tym scenariuszu, a hooków CodeMaster nie uznaje się za potwierdzone runtime.
- Rzeczywisty runtime G: jedno zlecenie wieloodcinkowe 4/4 `target_reached`, ze sprawdzeniem stanu gracza po każdym odcinku; 3,478.447 jednostki łącznie, bez teleportacji, obrażeń ani walki. Walidator wykrywania śmierci PASS 3/3 (symulowane gałęzie śmierci i zdrowy przypadek).
- Rzeczywisty runtime D/C: filtrowanie dokładnego typu i bufor capacity 32 potwierdzone; po przepełnieniu pozostały 32 wpisy, `dropped_total:44`, `overflow:true`. Dwa odczyty Xardasa oddalone o 9,5 s na tym SHA wykazały zmianę podstanu `(0) Ref:3`→`(9) Ref:3`, przy stałej czynności `ZS_READ_BOOKSTAND` i 15 zarejestrowanych callbackach percepcji w obu odczytach. To potwierdza zmianę obserwowanego stanu w tej rutynie, nie pełną historię AI ani percepcję celów.
- Rzeczywisty runtime I/H: fallback strafingu przesunął postać 212.278 w lewo i 212.021 w prawo; kierunki potwierdzone, orientacja odtworzona i wejście zwolnione. Watcher zaobserwował 6 próbek procesu, 6/6 skorelowanych pingów i `exit_observed`. Sterowanie boczne jest fallbackiem kierunku/chodu, a nie potwierdzeniem natywnych wejść `GAME_STRAFELEFT/RIGHT`.
- Automatycznie na aktualnym źródle: routing 79/79 nazw komend, mock 8/8 grup, walidacja sekwencji testowych oraz helpera trasy PASS; nie oznacza to semantycznego wykonania wszystkich komend w silniku. Test sekwencji timeoutu kontrolera na 6DAC przeszedł 5/5, ze zwolnieniem wejścia, post-checkiem i kolejnym pingiem. Osobny runtime zgodności v0.3.0 na 6DAC przeszedł 7/7 kontroli: `ping`, `vob`, `raycast`, `raycast_batch`, `surface_grid`, `camera_get` i `camera_restore`.
- Nie wykonano porównywalnego benchmarku tej DLL. Lokalny ZIP zawiera starszą DLL i nie jest zweryfikowaną paczką dla `57170021`. Kandydat nie został opublikowany.

## Wyniki historyczne — build 72DABD

- Historyczna DLL x86, build 72DABD: SHA-256 `72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303`.

Na historycznej DLL 72DABD, SHA-256 72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303, izolowany runtime kontrolera pokonał YGOBBO_GREEN: cztery potwierdzone zdarzenia OnDamage po 5 HP obniżyły cel z 20 do 0 HP. Zarejestrowano 5 prób ataku, reason:target_dead, 5662 ms, bohater 40/40 HP, input_released:true i działający kolejny ping. W tym przebiegu nie było próby bloku. Bufor zdarzeń odczytał ID 1–22 przy pojemności 512, dropped_total:0 i overflow:false.
Osobny test guarda na wcześniejszej DLL 75065B363D216C4F2DBF628E4E42A69C35FD91D2821D037D3AF5F83D39EEC792 rozpoczął się z bliskiej odległości: 47 impulsów GAME_PARADE, 47 wiadomości EV_PARADE, 382 klatki ataku przy obronie i 276 w zasięgu guarda; gracz pozostał przy 40/40 HP. Nie zarejestrowano ciosu rozstrzygniętego podczas obrony, więc jest to dowód nakładania się stanów, nie potwierdzenie redukcji obrażeń. Na 72DABD wykonano odrębny test z bliskiego startu: 0 prób ataku, 2 próby bloku, po 12 impulsów GAME_PARADE i wiadomości EV_PARADE, 185 klatek ataku przy obronie i 143 w zasięgu. W drugiej próbie move 13 wystąpił przy dystansie 135.3 i player_defending:true; HP gracza pozostało 40/40, ale nie zarejestrowano ciosu ani zmiany HP, a kontroler zakończył się no_progress po 12058 ms. Input zwolniono i kolejny ping działał. Efekt bloku nadal nie jest rozstrzygnięty.
- Ostatni test mock przed zmianą hooka obserwującego klatki AI zaliczył routing wszystkich 79 nazw oraz wybrane kontrole payloadów, typów JSON, potwierdzenia slota, deadline’u i anulowania. Po zmianie hooka nie powtórzono mocka. Testy zgodności wstecznej, blokady klienta, walidacji runnera, watchera i porównania snapshotów przeszły we wcześniejszych przebiegach. Siedmiostopniowa read-only sekwencja `diagnostic-smoke.json` przeszła w uruchomionym Gothicu.
- Nie jest to semantyczne wykonanie wszystkich 79 komend w silniku. Diagnostyczna sekwencja sprawdziła m.in. `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search` i `trade_state`.
- Wcześniejszy test `combat_engage` na Sheep (`target_vob_id` `w2-v11`) zakończył się `no_progress`, wykonał 0 prób ataku i nie zadał obrażeń; gracz bez wyposażonej broni zachował 40/40 HP. Na buildzie 46A467, w izolowanym Gothicu (NEWWORLD, własny slot 10, sztylet wyposażony i dobyty), `combat_engage` pokonał `YGOBBO_GREEN` w 3 602 ms: trzy trafienia `oCNpc::OnDamage` obniżyły HP celu 20→15→10→0; wynik `completed`, `reason=target_dead`, `dead:true`, `input_released:true`, gracz 40→40 HP i zero otrzymanych obrażeń. Drugi przebieg na tym samym buildzie zatrzymał się bez pokonania celu przy `minimum_player_health_reached` (cel 20→5, gracz 40→25, 15 prób ataku, 3 trafienia, wejście zwolnione); po zakończeniu kontrolera Goblin zadał jeszcze 5 HP. Pięć obserwacji stanu obrony nie pokryło się z rozstrzygnięciem żadnego trafienia jako `victim_defending_at_resolution:true`; udany przebieg nie podjął bloku.
- Na wcześniejszym buildzie 1108FAC1 `combat_engage` zgłosił `waiting_for_player_recovery` w 3 z 20 odczytów, po czym wznowił ataki i pokonał cel po 10 198 ms: 4 trafienia po 5 HP w 6 próbach, `reason=target_dead`, 118 klatek AI, gracz 40/40 HP i `input_released:true`.
- Wcześniejszy test route helpera na buildzie 019F6C38 zaplanował trzy waypointy. Podejście do startowego punktu zakończyło się `movement_stalled` po 3,832 ms i 279 klatkach AI; gracz przemieścił się o 1 308,903 jednostki, pozostał 824,239 jednostki od celu, a `input_released:true`. Późniejszy odczyt wykazał śmierć gracza (0/40 HP) po ataku `YGOBBO_GREEN`. Nie powtarzano testu w tym niebezpiecznym obszarze.
- Na wcześniejszej DLL 50550C81 `combat_engage` pokonał cel po 6 991 ms: 4 trafienia w 4 próbach, 100 klatek AI, HP 20→0; gracz zakończył z 40/40 HP, bez obrażeń, a wejście zwolniono. `waiting_for_player_recovery` pojawił się w 1/15 próbek. Historyczny build D3941B21 przetworzył bezpośrednie `combat_block` jako `GAME_PARADE`, lecz nie zaobserwował stanu obrony; późniejszy cios trafił przy `victim_defending_at_resolution:false`. Na wcześniejszej DLL 5AD6FBB1 kontroler zadał Goblinowi 5 HP (20→15), wysłał 25 `EV_PARADE` i zaobserwował `isDefending` przez 160 klatek; przeciwnik nie trafił w oknie guarda. Historyczna DLL 57514702 wykryła PREHIT: przy 160,979 jednostki gracz był poza limitem guarda 160, a 126 ms później, przy 148,414, hook `before_engine_ai` wysłał 11 `EV_PARADE`; `isDefending/PARADE` trwał 177 klatek, bez ciosu rozstrzygniętego podczas guarda. Kontroler wykonał 1 próbę, 0 trafień, Goblin 20/20 HP, gracz 40/40 HP; po 4 648 ms zakończył się z `max_attack_attempts`, `input_released:true`, a późniejszy `ping` zadziałał. Build 57514702 potwierdza wczesne wykrycie, wysłanie i stan obrony, ale nie redukcję obrażeń ani pokonanie celu. Uniknięcie konkretnego ataku pozostaje niepotwierdzone. Wyposażenie, handel, zamki, triggery oraz przepełnienie bufora nie zostały wtedy powtórzone; nie wykonano porównywalnego benchmarku. Wcześniejsze buildy mają częściowe potwierdzenia wyposażenia i handlu. Sprzedaż można cofnąć tylko wtedy, gdy gracz ma dość złota na transfer odwrotny. Wytrych nie ma komendy wykonawczej, a bezpośrednia aktywacja triggera nie jest zaimplementowana.
- W najnowszym przebiegu walki wszystkie 66 plików zapisów izolowanego testbedu zachowały SHA-256; nie utworzono, nie nadpisano ani nie usunięto żadnego zapisu. Testbed wrócił do bazowej DLL i konfiguracji, bez aktywnego procesu.

## Znane ograniczenia

- Kontroler walki jest ograniczoną maszyną stanów, nie autonomicznym graczem. Nie tworzy ani nie wybiera broni, nie wykonuje pathfindingu, nie stosuje automatycznego uniku i może zakończyć się bez próby ataku.
- `trade_state` raportuje stan aktywnego widoku handlu; osobne komendy odczytują wiersze, etapują transfer, zatwierdzają go lub próbują wycofać. Wycofanie wymaga możliwego transferu odwrotnego. `lock_state` nie ujawnia sekwencji wytrycha ani nie wykonuje otwierania; `mob_inspect` jest diagnostyczne.
- `trigger_search` i `trigger_inspect` są pasywne. Historia aktywacji i dynamiczne powiązania skryptowe są niedostępne.
- Zdarzenia `oCNpc::OnDamage` potwierdzają utratę HP, ale inne kategorie są próbkowane lub opisują wysłane żądanie; brak zdarzenia nie dowodzi braku działania.
- Route helper dziedziczy ograniczenia `player_walk_to`: nie omija przeszkód ani zagrożeń, a grafowa trasa nie dowodzi fizycznej przechodniości. Historyczna próba na buildzie `019F6C38` zakończyła się śmiercią gracza; zdrowa trasa 4/4 na `57170021` nie testowała śmierci, utknięcia ani przeszkód.
- Nie wykonano benchmarku finalnej DLL. Starszych pomiarów nie przypisuje się tej kompilacji.

## Pliki kandydata

- Lokalna paczka: `release/ZenGinDevBridge-0.4.0-win32.zip`.
- Suma archiwum i DLL: `release/SHA256SUMS-v0.4.0.txt`.
- Kandydat nie został opublikowany, nie ma taga `v0.4.0` i nie został wdrożony do GO3 ani GO3 DEV.

---

<a id="english-v040"></a>
# ZenGin DevBridge v0.4.0 — local candidate

**Unpublished candidate · Windows x86 · protocol 1 · 79 API commands**

## Scope

- Retained all 57 v0.3.0 commands and added 22: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search`, and `trigger_inspect`.
- Added a bounded local test-sequence runner and four generic fixtures. Mutating sequences require `-AllowMutations`; their steps cannot be automatically retried; assertions and conditions distinguish a tested-feature failure from a transport problem.
- Added `Invoke-DevBridgeRoute.ps1`, which combines a WayNet route with successive `player_walk_to` attempts, and passive `Watch-DevBridgeSession.ps1` monitoring for a selected process and plugin marker.
- The event buffer now reports the `oCNpc::OnDamage` hook, combat input attempts/results, and sampled inventory and equipment changes. Capacity is 32–2048 entries, default 256.
- New state-changing operations are gated by the disabled-by-default `allow_combat_control` or existing `allow_world_interactions` setting.

## Verification

- Historical local candidate Windows x86 DLL, build 57514702: SHA-256 `57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C`.
- The last mock before the AI-frame observation hook changed passed routing for all 79 names and selected checks for payloads, JSON types, slot confirmation, deadlines, and cancellation. The mock has not been rerun since that hook change. Backward-compatibility, client-lock, runner-validation, watcher, and snapshot-comparison tests passed in earlier runs. The seven-step read-only diagnostic-smoke.json sequence passed in running Gothic.
- This is not semantic execution of all 79 commands in the engine. The diagnostic sequence checked `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search`, and `trade_state`, among other response assertions.
- `combat_engage` was tested against Sheep (`target_vob_id` `w2-v11`): the controller ended with `no_progress`, made 0 attack attempts, dealt no damage, and the player remained at 40/40 HP. The player had no equipped weapon. A hit, block, dodge, opponent defeat, active-fight cancellation, and controller timeout were not confirmed.
- The route helper planned three waypoints. The approach to the start waypoint ended with `movement_stalled` after 3,832 ms and 279 AI frames; the player moved 1,308.903 units, remained 824.239 units from the target, and reported `input_released:true`. A later read showed the player dead (0/40 HP) after an attack by `YGOBBO_GREEN`. The test was not repeated in this dangerous area.
- On earlier DLL 50550C81, `combat_engage` defeated the target after 6,991 ms: four hits in four attempts, 100 AI frames, HP 20→0; the player ended at 40/40 HP, took no damage, and input was released. `waiting_for_player_recovery` appeared in 1/15 samples. Historical build D3941B21 processed direct `combat_block` as `GAME_PARADE` but did not observe a defending state; a later hit resolved with `victim_defending_at_resolution:false`. On earlier DLL 5AD6FBB1, the controller dealt 5 HP to the Goblin (20→15), submitted 25 `EV_PARADE` messages, and observed `isDefending` for 160 frames; the opponent did not hit during that guard. Historical DLL 57514702 detected PREHIT: at 160.979 units the player was outside the 160-unit guard limit; 126 ms later, at 148.414, the `before_engine_ai` hook sent 11 `EV_PARADE` messages; `isDefending/PARADE` lasted 177 frames with no hit resolving during the guard. The controller made 1 attempt and landed 0 hits; Goblin remained at 20/20 HP, player at 40/40 HP. It ended after 4,648 ms with `max_attack_attempts` and `input_released:true`; a later `ping` succeeded. That build confirms early detection, submission, and a defending state, but not damage reduction or defeat. Avoiding a specific attack remains unconfirmed. Equipment, trade, locks, triggers, and buffer overflow have not been retested on that build; no comparable benchmark was taken. Earlier builds provide partial runtime confirmation for equipment and trade. Sale rollback requires enough player gold for the reverse transfer. There is no lockpick action; direct trigger activation is not implemented.
- All 54 files in the isolated testbed save manifest retained their sizes and SHA-256 values. No save was created, overwritten, or deleted.

## Known limitations

- The combat controller is a bounded state machine, not an autonomous player. It does not create or select weapons, pathfind, automatically dodge, and may finish without an attack attempt.
- `trade_state` reports the active trade view; dedicated commands list rows, stage a transfer, commit it, or attempt to roll it back. Rollback requires the reverse transfer to be possible. `lock_state` does not reveal the lockpick sequence or open the lock. `mob_inspect` is diagnostic.
- `trigger_search` and `trigger_inspect` are passive. Activation history and dynamic script links are unavailable.
- `oCNpc::OnDamage` events confirm HP loss, while other categories are sampled or describe a submitted request; absence of an event does not prove that nothing happened.
- The route helper inherits `player_walk_to` limitations: it does not avoid obstacles or threats, and a graph route does not prove physical traversability. The test attempt ended with the player dying.
- No benchmark was taken for the final DLL. Older measurements are not attributed to this build.

## Candidate files

- Istniejący lokalny ZIP `release/ZenGinDevBridge-0.4.0-win32.zip` zawiera starszą DLL o SHA-256 `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`; nie jest paczką dla bieżącego kandydata `57170021` i wymaga ponownego zbudowania oraz weryfikacji.
- Suma SHA-256 obecnego ZIP-a to `95F66127D3688618E283DBB949631D7053C43D413E57956DE7B68015673E8C9E`; plik `release/SHA256SUMS-v0.4.0.txt` nadal opisuje starsze archiwum i wymaga odświeżenia po akceptacji.
- Bieżący kandydat nie został opublikowany, nie ma taga `v0.4.0` ani paczki publicznej i nie został wdrożony do GO3 ani GO3 DEV.

---

<a id="polski"></a>
# ZenGin DevBridge v0.3.0

**Pre-release · Windows x86 · protokół 1**

## Zmiany

- API rozszerzono z 31 do 57 komend, zachowując istniejące formaty żądań i protokół 1.
- Nowe obszary obejmują stan gry i menu, bezpieczny odczyt i obsługę zapisów, dialogi i ich historię, interakcje ze światem i ekwipunkiem oraz ograniczony bufor zdarzeń runtime.
- Operacje zmieniające stan wymagają osobnych uprawnień, domyślnie wyłączonych. Wczytywanie i nadpisywanie zapisów wymagają potwierdzenia slotu.
- Paczka zawiera 29 wymaganych plików: DLL, klienta PowerShell, dokumentację PL/EN, skrypty użytkowe i wszystkie noty licencyjne. Gra, testbed i zapisy testowe nie są dołączone.

## Weryfikacja

- SHA-256 zweryfikowanej DLL: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. Nie przebudowywano jej przy przygotowaniu wydania.
- DLL została uruchomiona w izolowanym Gothic II 2.6 (fix) z Union 1.0M. Klient z paczki potwierdził komunikację i `ping` zgłaszający wersję `0.3.0` oraz protokół `1`; sprawdzono menu, operacje na własnych zapisach testowych, rozmowę z Xardasem i odzyskanie sterowania po dialogu.
- Interakcja z łóżkiem wykorzystała zwykłe wejście `GAME_ACTION` przez hook AI gracza. Diagnostyka potwierdziła zmianę stanu ciała i powiązanie z obiektem; menu wyboru snu jest obecnie klasyfikowane jako widok związany z `PC_HERO`.
- Automatyczny test klienta i mock routingu zaliczył wszystkie 57 nazw komend, pola payloadu, typy JSON, potwierdzenie slotu, deadline, anulowanie i kolejny `ping`. To nie jest semantyczne wykonanie wszystkich 57 komend w silniku. Siedem kontroli zgodności klienta i test współbieżności blokady również przeszły.
- Trasę ruchu złożoną z 22 odcinków WayNetu przetestowano na wcześniejszej DLL 0A74; nie powtarzano jej na finalnej DLL. Dla finalnej kompilacji nie wykonano benchmarku.

## Ograniczenia

- Sterowanie boczne pozostaje eksperymentalne. `player_walk_to` nie omija przeszkód; wynik wyznaczenia trasy lub zakończenia żądania sam w sobie nie potwierdza przechodniości.
- Rozpoznawanie dialogów nie odróżnia jeszcze poprawnie widoku wyboru snu od widoku dialogu NPC.
- Obsługa zdarzeń jest częściowa: bufor raportuje obserwowane zmiany świata, gracza, pauzy, menu, dialogu i operacji zapisu/odczytu oraz próby interakcji. Nie śledzi niezawodnie wszystkich śmierci i obrażeń NPC, triggerów, zmian moverów ani dziennika.
- Skanowanie ma ograniczone budżety czasu, inspekcja moverów jest pasywna, a niepusta hierarchia VObów nie została potwierdzona w testowanej scenie.
- Wcześniejsze pomiary wydajności dotyczą starszych DLL i nie opisują v0.3.0.

## Pliki wydania

- [Pobierz paczkę Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip)
- [Sumy kontrolne SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt)
- [Strona wydania v0.3.0](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0)

<a id="english"></a>
# ZenGin DevBridge v0.3.0

**Pre-release · Windows x86 · protocol 1**

## Changes

- The API grew from 31 to 57 commands while preserving existing request formats and protocol 1.
- New areas include game state and menus, safe save inspection and operations, dialogue and its history, world and inventory interactions, and a bounded runtime event buffer.
- State-changing operations require separate permissions, disabled by default. Loading and overwriting saves require slot confirmation.
- The package contains all 29 required files: the DLL, PowerShell client, PL/EN documentation, utility scripts, and all license notices. The game, testbed, and test saves are not included.

## Verification

- SHA-256 of the verified DLL: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. It was not rebuilt for release preparation.
- The DLL ran in isolated Gothic II 2.6 (fix) with Union 1.0M. The bundled client confirmed communication and `ping` reporting version `0.3.0` and protocol `1`; checks covered menus, operations on test-owned saves, a conversation with Xardas, and control restoration after dialogue.
- The bed interaction used ordinary `GAME_ACTION` input through the player AI hook. Diagnostics confirmed a body-state change and binding to the object; the sleep-choice menu is currently classified as a view associated with `PC_HERO`.
- The automated client and mock-routing test passed all 57 command names, payload fields, JSON types, slot confirmation, deadline, cancellation, and a subsequent `ping`. This is not semantic execution of all 57 commands in the engine. Seven client compatibility checks and the client-lock concurrency test also passed.
- A 22-segment WayNet route was tested on earlier DLL 0A74; it was not repeated on the final DLL. No benchmark was taken for the final build.

## Limitations

- Lateral control remains experimental. `player_walk_to` does not avoid obstacles; a computed route or completed request alone does not confirm traversability.
- Dialogue detection does not yet reliably distinguish the sleep-choice view from an NPC dialogue view.
- Event support is partial: the buffer reports observed world, player, pause, menu, dialogue, save/load changes, and interaction attempts. It does not reliably track all NPC deaths and damage, triggers, mover changes, or journal changes.
- Scans have bounded time budgets, mover inspection is passive, and non-empty VOb hierarchies were not confirmed in the tested scene.
- Earlier performance samples describe older DLLs and do not characterize v0.3.0.

## Release files

- [Download the Windows x86 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip)
- [SHA-256 checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt)
- [v0.3.0 release page](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0)
