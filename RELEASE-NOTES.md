[🇵🇱 Polski](#polski) | [🇬🇧 English](#english)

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