[🇵🇱 Polski](#polski-v040) | [🇬🇧 English](#english-v040)

<a id="polski-v040"></a>
# ZenGin DevBridge v0.4.0 — kandydat lokalny

**Nieopublikowany kandydat · Windows x86 · protokół 1 · 75 komend API**

## Zakres zmian

- Zachowano wszystkie 57 komend v0.3.0 i dodano 18 nowych: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `mob_inspect`, `lock_state`, `trigger_search` i `trigger_inspect`.
- Dodano lokalny, ograniczony runner sekwencji testowych oraz cztery uniwersalne fixtures. Mutujące sekwencje wymagają `-AllowMutations`, nie można automatycznie ponawiać ich kroków, a asercje i warunki rozróżniają błąd testowanej funkcji od problemu transportu.
- Dodano `Invoke-DevBridgeRoute.ps1`, który łączy trasę WayNetu z kolejnymi próbami `player_walk_to`, oraz pasywny `Watch-DevBridgeSession.ps1` do obserwacji wskazanego procesu i znacznika pluginu.
- Bufor zdarzeń raportuje teraz hook `oCNpc::OnDamage`, próby i wyniki wejść bojowych oraz próbkowane zmiany ekwipunku i wyposażenia. Pojemność wynosi 32–2048 wpisów, domyślnie 256.
- Nowe operacje zmieniające stan są chronione przez domyślnie wyłączone `allow_combat_control` lub istniejące `allow_world_interactions`.

## Weryfikacja

- Finalna lokalna DLL x86: SHA-256 `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`.
- Testy automatyczne zaliczyły routing wszystkich 75 nazw komend, test zgodności wstecznej, współbieżną blokadę klienta, walidację runnera, testy watcher oraz porównania snapshotów. Siedmiostopniowa read-only sekwencja `diagnostic-smoke.json` przeszła w uruchomionym Gothicu.
- To nie jest semantyczne wykonanie wszystkich 75 komend w silniku. Diagnostyczna sekwencja sprawdziła m.in. `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search` i `trade_state`.
- `combat_engage` przetestowano na Sheep (`target_vob_id` `w2-v11`): kontroler zakończył się `no_progress`, wykonał 0 prób ataku, nie zadał obrażeń, a gracz zachował 40/40 HP. Gracz nie miał wyposażonej broni. Nie potwierdzono trafienia, bloku, uniku, pokonania przeciwnika, anulowania trwającej walki ani timeoutu kontrolera.
- Route helper zaplanował trzy waypointy. Podejście do startowego punktu zakończyło się `movement_stalled` po 3,832 ms i 279 klatkach AI; gracz przemieścił się o 1 308,903 jednostki, pozostał 824,239 jednostki od celu, a `input_released:true`. Późniejszy odczyt wykazał śmierć gracza (0/40 HP) po ataku `YGOBBO_GREEN`. Nie powtarzano testu w tym niebezpiecznym obszarze.
- Nie testowano runtime zakładania/ściągania przedmiotu, handlu, zamków, aktywacji triggerów, przepełnienia bufora zdarzeń ani benchmarku finalnej DLL. Handel i wytrychy nie mają komend wykonawczych; aktywacja triggerów nie jest zaimplementowana.
- Wszystkie 54 pliki w manifeście zapisów izolowanego testbedu zachowały rozmiary i SHA-256. Żaden zapis nie został utworzony, nadpisany ani usunięty.

## Znane ograniczenia

- Kontroler walki jest ograniczoną maszyną stanów, nie autonomicznym graczem. Nie tworzy ani nie wybiera broni, nie wykonuje pathfindingu, nie stosuje automatycznego uniku i może zakończyć się bez próby ataku.
- `trade_state` jedynie odczytuje aktywny widok handlu; nie ma komend kupna/sprzedaży. `lock_state` nie ujawnia sekwencji wytrycha; nie ma akcji wytrycha. `mob_inspect` jest diagnostyczne.
- `trigger_search` i `trigger_inspect` są pasywne. Historia aktywacji i dynamiczne powiązania skryptowe są niedostępne.
- Zdarzenia `oCNpc::OnDamage` potwierdzają utratę HP, ale inne kategorie są próbkowane lub opisują wysłane żądanie; brak zdarzenia nie dowodzi braku działania.
- Route helper dziedziczy ograniczenia `player_walk_to`: nie omija przeszkód ani zagrożeń, a grafowa trasa nie dowodzi fizycznej przechodniości. Próba w tym teście zakończyła się śmiercią gracza.
- Nie wykonano benchmarku finalnej DLL. Starszych pomiarów nie przypisuje się tej kompilacji.

## Pliki kandydata

- Lokalna paczka: `release/ZenGinDevBridge-0.4.0-win32.zip`.
- Suma archiwum i DLL: `release/SHA256SUMS-v0.4.0.txt`.
- Kandydat nie został opublikowany, nie ma taga `v0.4.0` i nie został wdrożony do GO3 ani GO3 DEV.

---

<a id="english-v040"></a>
# ZenGin DevBridge v0.4.0 — local candidate

**Unpublished candidate · Windows x86 · protocol 1 · 75 API commands**

## Scope

- Retained all 57 v0.3.0 commands and added 18: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `mob_inspect`, `lock_state`, `trigger_search`, and `trigger_inspect`.
- Added a bounded local test-sequence runner and four generic fixtures. Mutating sequences require `-AllowMutations`; their steps cannot be automatically retried; assertions and conditions distinguish a tested-feature failure from a transport problem.
- Added `Invoke-DevBridgeRoute.ps1`, which combines a WayNet route with successive `player_walk_to` attempts, and passive `Watch-DevBridgeSession.ps1` monitoring for a selected process and plugin marker.
- The event buffer now reports the `oCNpc::OnDamage` hook, combat input attempts/results, and sampled inventory and equipment changes. Capacity is 32–2048 entries, default 256.
- New state-changing operations are gated by the disabled-by-default `allow_combat_control` or existing `allow_world_interactions` setting.

## Verification

- Final local Windows x86 DLL: SHA-256 `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`.
- Automated checks passed for routing all 75 command names, backward compatibility, concurrent client locking, runner validation, watcher tests, and snapshot comparison. The seven-step read-only `diagnostic-smoke.json` sequence passed in running Gothic.
- This is not semantic execution of all 75 commands in the engine. The diagnostic sequence checked `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search`, and `trade_state`, among other response assertions.
- `combat_engage` was tested against Sheep (`target_vob_id` `w2-v11`): the controller ended with `no_progress`, made 0 attack attempts, dealt no damage, and the player remained at 40/40 HP. The player had no equipped weapon. A hit, block, dodge, opponent defeat, active-fight cancellation, and controller timeout were not confirmed.
- The route helper planned three waypoints. The approach to the start waypoint ended with `movement_stalled` after 3,832 ms and 279 AI frames; the player moved 1,308.903 units, remained 824.239 units from the target, and reported `input_released:true`. A later read showed the player dead (0/40 HP) after an attack by `YGOBBO_GREEN`. The test was not repeated in this dangerous area.
- Runtime equip/unequip, trade, locks, trigger activation, event-buffer overflow, and a final-DLL benchmark were not tested. Trade and lockpicking have no action commands; trigger activation is not implemented.
- All 54 files in the isolated testbed save manifest retained their sizes and SHA-256 values. No save was created, overwritten, or deleted.

## Known limitations

- The combat controller is a bounded state machine, not an autonomous player. It does not create or select weapons, pathfind, automatically dodge, and may finish without an attack attempt.
- `trade_state` only reads an active trade view; there are no buy/sell commands. `lock_state` does not reveal the lockpick sequence; there is no lockpick action. `mob_inspect` is diagnostic.
- `trigger_search` and `trigger_inspect` are passive. Activation history and dynamic script links are unavailable.
- `oCNpc::OnDamage` events confirm HP loss, while other categories are sampled or describe a submitted request; absence of an event does not prove that nothing happened.
- The route helper inherits `player_walk_to` limitations: it does not avoid obstacles or threats, and a graph route does not prove physical traversability. The test attempt ended with the player dying.
- No benchmark was taken for the final DLL. Older measurements are not attributed to this build.

## Candidate files

- Local package: `release/ZenGinDevBridge-0.4.0-win32.zip`.
- Archive and DLL checksums: `release/SHA256SUMS-v0.4.0.txt`.
- The candidate has not been published, has no `v0.4.0` tag, and has not been deployed to GO3 or GO3 DEV.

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
