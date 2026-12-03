[🇵🇱 Polski](README.md) | [🇬🇧 English](README.en.md)

# ZenGin DevBridge

Lokalny plugin diagnostyczny i automatyzacyjny dla **Gothic II: Noc Kruka (x86)**. Udostępnia dane działającego silnika ZenGin przez Union API, pozwalając modderom, skryptom i agentom AI obserwować świat gry oraz wykonywać kontrolowane testy rozgrywki. Komunikacja odbywa się przez lokalne pliki JSON; plugin nie otwiera portu sieciowego ani nie wysyła telemetrii.

**Najnowsze publiczne wydanie: v0.3.0 (Pre-release). Lokalny kandydat v0.4.0: 79 komend API · protokół 1 · licencja MIT.** Kandydat nie został opublikowany.

Wydanie v0.3.0 zachowuje 31 komend dostępnych w v0.2.0 i dodaje 26 nowych. Zmiany stanu wymagają osobnych uprawnień, domyślnie wyłączonych.

[Pobierz ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip) · [Informacje o wydaniu](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0) · [SHA-256 ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt)

## Możliwości

| Obszar | Co umożliwia |
| --- | --- |
| Obiekty świata | Inspekcja, wyszukiwanie i dostępne relacje hierarchii VObów. |
| Geometria i kolizje | Raycasty pojedyncze i grupowe, siatki powierzchni, sondy podłoża oraz przeszkód bohatera. |
| NPC i bohater | Odczyt dostępnych danych o pozycji, zdrowiu, AI, rutynie, animacji, ekwipunku i stanie ruchu. |
| WayNet | Wyszukiwanie waypointów, analiza grafu i obliczanie tras grafowych. |
| Daedalus | Wyszukiwanie symboli, typowany odczyt int, float, string i zakresów tablic; opcjonalna wysyłka skonfigurowanych scenariuszy. |
| Ruchome obiekty | Odczyt stanu, parametrów i klatek kluczowych zCMovera. |
| Kamera i obraz | Odczyt, opcjonalne ustawianie i przywracanie kamery oraz zapis klatki TGA. |
| Sterowanie bohaterem | Opcjonalny teleport, obrót, rzeczywista próba ruchu i dojścia do celu. |
| Monitoring | Ograniczone czasowo próbkowanie stanu bohatera, NPC lub movera. |
| Testy mechanik (kandydat v0.4.0) | Diagnostyka walki i obrażeń, podstawowe działania bojowe, stan interaktywnych obiektów, pasywny odczyt triggerów oraz skrypty do sekwencji testowych i monitorowania procesu. |

Przykładowe zastosowania: diagnozowanie kolizji schodów i platform, sprawdzanie stanu NPC i zmiennych fabularnych, kontrolowanie działania WayNetu, porównywanie pozycji obiektów, rejestrowanie potwierdzonych obrażeń i uruchamianie powtarzalnych sekwencji diagnostycznych w instalacji testowej.

## Wymagania

- Windows 10 lub nowszy; Gothic II: Noc Kruka x86 z kompatybilnym Unionem.
- Zweryfikowano Gothic II 2.6 (fix) i Union 1.0M. Inne konfiguracje wymagają osobnych testów.
- Windows PowerShell 5.1 lub PowerShell 7 do klienta; route helper, runner sekwencji i watcher wymagają PowerShell 7.
- Gotowa DLL nie wymaga kompilatora, CMake, Ninja ani Git.

## Szybki start

1. Pobierz i rozpakuj [wydanie v0.3.0](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip).
2. Zamknij grę i wykonaj kopię zapasową konfiguracji Union oraz dotychczasowej DLL, jeśli istnieje.
3. Skopiuj `ZenGinDevBridge.dll` do `<game-root>\System\Autorun\`.
4. Uruchom grę i wczytaj świat. Zaczekaj na utworzenie katalogu wymiany `<game-root>\ZenGinDevBridge\`.
5. Otwórz PowerShell w rozpakowanym katalogu paczki i dostosuj ścieżkę gry:

```powershell
$client = '.\client\powershell\Query-DevBridge.ps1'
$gameRoot = 'C:\Games\Gothic II'
& $client -GameRoot $gameRoot -Command ping
& $client -GameRoot $gameRoot -Command player_state
```

Sprawdź `ok`, `plugin_version`, `protocol_version`, `world_ready` oraz `capabilities` odpowiedzi na `ping` przed kolejnymi zapytaniami. Katalog wymiany musi być zapisywalny; klient może też przyjąć parametr `-ExchangeDirectory`.

## Przykłady użycia

```powershell
& $client -GameRoot $gameRoot -Command vob -Name PC_HERO
& $client -GameRoot $gameRoot -Command vob_search -PayloadJson '{"class_contains":"zCMover","limit":20}'
& $client -GameRoot $gameRoot -Command waypoint_search -PayloadJson '{"limit":20}'
& $client -GameRoot $gameRoot -Command daedalus_read -PayloadJson '{"symbol":"TRUE","count":1}'
& $client -GameRoot $gameRoot -Command screenshot
```

Pełną odpowiedź JSON można zapisać przez `-SaveJsonPath`; eksport CSV jest przeznaczony dla `raycast_batch` i `surface_grid`.

```powershell
$payload = @{ default_flags = 1058; probes = @(@{ start = @(100,1000,200); direction = @(0,-1500,0) }) } | ConvertTo-Json -Depth 4 -Compress
& $client -GameRoot $gameRoot -Command raycast_batch -PayloadJson $payload -SaveJsonPath '.\raycasts.json' -ExportCsvPath '.\raycasts.csv'
```

## Agenci AI

Codex, Claude Code i inne narzędzia z dostępem do lokalnego terminala mogą wywoływać klienta PowerShell i analizować jego odpowiedzi. Nie jest wymagany serwer MCP. Przykładowe polecenie dla agenta:

> Sprawdź wersję i możliwości przez ping. Odczytaj player_state i player_collision oraz wyszukaj pobliskie obiekty. Zinterpretuj dane, odróżnij brak danych od wartości zerowych i nie zmieniaj stanu gry.

Klient lub agent wysyłający JSON bezpośrednio powinien serializować żądania, stosować unikalne identyfikatory i aktualne terminy oraz czekać na pasującą odpowiedź. Zobacz [API](docs/API.md).

## Konfiguracja i bezpieczeństwo

Opcjonalny plik `ZenGinDevBridge.config.json` umieść w katalogu głównym gry obok folderu `System`.

```json
{
  "config_version": 1,
  "exchange_directory": "ZenGinDevBridge",
  "allow_camera_control": false,
  "allow_scenario_start": false,
  "allow_player_control": false,
  "allow_menu_control": false,
  "allow_save_operations": false,
  "allow_dialogue_control": false,
  "allow_world_interactions": false,
  "allow_combat_control": false
}
```

Domyślnie operacje ustawiania kamery, wysyłania scenariuszy, sterowania bohaterem, obsługi menu, zapisów, dialogów, interakcji ze światem i walki są wyłączone. `camera_restore` i `combat_cancel` pozostają dostępne do bezpiecznego zakończenia lub przywrócenia; komendy odczytowe nie zmieniają stanu gry. `screenshot` zapisuje plik obrazu lokalnie.

Po zmianie konfiguracji uruchom grę ponownie. Operacje zmieniające stan wykonuj tylko za zgodą użytkownika w odpowiedniej instalacji testowej. Przykład po włączeniu `allow_player_control`, sprawdzeniu możliwości i zakończeniu dialogów:

```powershell
& $client -GameRoot $gameRoot -Command player_move -PayloadJson '{"direction":"forward","duration_ms":1000}'
```

Sprawdź rzeczywisty dystans i `input_released`; samo wykonanie żądania nie oznacza ruchu. Wysyłanie scenariuszy wymaga osobnej konfiguracji mapowania symboli opisanej w [API](docs/API.md#konfiguracja-lokalna).

## Znane ograniczenia

- `player_walk_to` nie omija przeszkód; trasy WayNetu i sondy kolizji nie gwarantują fizycznej przechodniości.
- Chodzenie do przodu i dojście do celów potwierdzono. Sterowanie boczne pozostaje eksperymentalne: w sprawdzonej konfiguracji wejście pluginu nie zmieniało X/Z, choć klawiatura działała.
- Rozpoczęcie rozmowy zależy od zwykłych warunków silnika i dostępności NPC. W v0.3.0 potwierdzono wybór odpowiedzi, odczyt tekstu i historię dialogu; widok wyboru pory snu z łóżka jest obecnie klasyfikowany przez API dialogów jako widok związany z `PC_HERO`.
- Część skanów ma ograniczony budżet czasu i może zwrócić niepełne wyniki. Inspekcja triggerów i moverów jest pasywna; nie ujawnia historii aktywacji ani nie uruchamia mechanizmów. Diagnostyka AI NPC opiera się na dostępnych polach `npc_inspect`; nie udostępnia pełnych kolejek percepcji i nawigacji.
- API handlu udostępnia odczyt `trade_state`/`trade_items` oraz etapowanie i potwierdzanie operacji przez `trade_transfer`, `trade_commit` i `trade_cancel`; testy runtime na wcześniejszym buildzie potwierdziły sprzedaż, kupno i anulowanie kupna. Anulowanie sprzedaży może być niemożliwe, gdy gracz nie ma złota na transfer odwrotny. `lock_state` jest diagnostyczne; API nie wykonuje wytrycha. W testbedzie potwierdzono wyposażenie, dobycie, schowanie, zdjęcie po schowaniu i upuszczenie sztyletu; `inventory_unequip` nie zdejmuje broni, gdy jest ona w dłoni.
- Kontroler walki jest ograniczoną maszyną stanów, nie autonomicznym graczem. Na wcześniejszej DLL 50550C81 pokonał Goblina czterema trafieniami w czterech próbach; oczekiwanie na odzyskanie po animacji pojawiło się w 1/15 próbek. Na wcześniejszej DLL 5AD6FBB1 wysłał 25 EV_PARADE w oknie 2,5 s i zaobserwował isDefending przez 160 klatek, ale przeciwnik nie trafił w tym oknie. Na bieżącej DLL 57514702 wykrył PREHIT i wysłał 11 EV_PARADE; isDefending/PARADE trwał 177 klatek, lecz żaden cios nie rozstrzygnął się podczas guarda. Kontroler wykonał 1 próbę, 0 trafień; gracz miał 40/40 HP, Goblin 20/20 HP. Zakończył się z max_attack_attempts po 4 648 ms i zwolnił wejście. Redukcja obrażeń, unik konkretnego ciosu i pokonanie celu na bieżącym SHA pozostają niepotwierdzone.
- Route helper wykonuje kolejno `player_walk_to` dla punktów grafowej trasy. W jednym teście runtime pojedyncze zlecenie osiągnęło bezpieczną trasę podejścia oraz trzy kolejne waypointy WayNetu (`target_reached`, `input_released:true`); osobna próba w rejonie wrogiego goblina zakończyła się `movement_stalled` i śmiercią gracza. Narzędzie nie stosuje pathfindingu fizycznego ani omijania przeszkód; trasa grafowa nie gwarantuje bezpiecznej ani fizycznej przechodniości.
- Rejestrowanie zdarzeń jest częściowe. Hook `oCNpc::OnDamage` potwierdza zmianę HP uczestnika, ale wiele zmian świata jest wykrywanych okresowo albo raportowanych jako próba API; brak wpisu nie dowodzi, że zdarzenie nie zaszło. Nie wykonano testu przepełnienia bufora.
- Watcher obserwuje wskazany proces, jego zasoby, responsywność okna i znacznik pluginu; w sesji Gothica wykrył zamknięcie wybranego PID. Domyślnie pasywnie koreluje oczekujące żądania JSON z odpowiedziami i terminami, raportuje timeout bez uznawania go za potwierdzone zawieszenie, a opcjonalnie odczytuje nowe linie z podanych logów. Opcjonalna flaga `-ProbeApi` wysyła okresowy tylko odczytowy `ping`, gdy wymiana jest wolna; domyślnie watcher nie wysyła żądań API. Runtime na DLL 43D4 potwierdził korelację ID, `plugin_version=0.4.0`, `world_ready=true` i zakończenie obserwowanego PID. Nie zamyka ani nie restartuje procesu. Nie wykonano benchmarku finalnej DLL.

## Lokalny kandydat v0.4.0

Kandydat zachowuje 57 dotychczasowych komend i protokół 1, dodając 22 nazwy: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search` i `trigger_inspect`. Test mock protokołu sprawdził routing wszystkich 79 nazw, lecz nie dowodzi semantycznego działania wszystkich funkcji w silniku. Sekwencja odczytowa 7/7 przeszła w uruchomionym Gothicu, a osobny celowo niespełniony warunek poprawnie zwrócił `FAIL`.

Nowe narzędzia to `Invoke-DevBridgeTestSequence.ps1`, `Invoke-DevBridgeRoute.ps1` i `Watch-DevBridgeSession.ps1`. Sekwencje przyjmują ograniczone pliki JSON z asercjami; komendy zmieniające stan wymagają `-AllowMutations`. Route helper domyślnie planuje bez ruchu; wykonanie wymaga `-Execute -AllowControl` oraz lokalnego `allow_player_control:true`.

```powershell
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot $gameRoot -ValidateOnly
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeRoute.ps1 -Start 'WP_START' -Target 'WP_TARGET' -GameRoot $gameRoot -PlanOnly
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30 -ProbeApi
```

Pełne szczegóły kandydata, zakres testów oraz SHA-256 DLL zawiera [lokalny opis kandydata](RELEASE-NOTES.md) i [raport testbedu](docs/TESTBED-STATUS.md). Bieżąca skompilowana DLL x86 (2026-12-03) ma SHA-256 `57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C`. Ostatni mock potwierdził routing 79/79 nazw przed zmianą hooka obserwującego klatki AI; po tej zmianie nie został powtórzony. W bieżącym runtime hook wykrył PREHIT, a po wejściu Goblina w zasięg guarda wysłał 11 wiadomości `EV_PARADE`; stan `isDefending/PARADE` trwał 177 klatek. Nie rozstrzygnął się wtedy żaden cios, więc redukcja obrażeń nie jest potwierdzona. Kontroler wykonał 1 próbę i 0 trafień, Goblin pozostał przy 20/20 HP, a gracz przy 40/40 HP; zakończenie `max_attack_attempts` po 4 648 ms zwolniło wejście, a późniejszy `ping` zadziałał. Pokonanie Goblina potwierdzono wcześniej na DLL 5AD6FBB1 (20→0 HP, 2 trafienia, 3 próby), ale nie na bieżącym SHA. Ruch `combat_dodge` o 3,502 jednostki potwierdzono na wcześniejszej DLL 46A467; uniknięcie konkretnego ciosu pozostaje niepotwierdzone. Kandydat nie ma publicznego taga ani paczki.

## Publiczne wydanie v0.3.0

Wydanie dodaje 26 komend API przy zachowaniu 31 dotychczasowych komend i protokołu 1. Rozszerza stan gry poza światem, niezależną od języka obsługę menu, odczyt i bezpieczne zarządzanie zapisami, dialogi i ich historię, interakcje ze światem i ekwipunkiem oraz ograniczony bufor zdarzeń runtime. Zawiera narzędzia PowerShell do tworzenia i porównywania snapshotów przed i po wczytaniu.

Zmiany stanu wymagają osobnych uprawnień, domyślnie wyłączonych. Test protokołu z klientem z paczki zaliczył wszystkie 57 nazw komend, pola payloadu, typy JSON, potwierdzenie slotu, termin żądania, anulowanie i kolejny `ping`. Test mock sprawdza akceptację i routing komend, nie pełne działanie wszystkich 57 funkcji w silniku. Siedem kontroli zgodności wykonano klientem z ZIP-a; osobny test blokady sprawdził współbieżną pracę klientów. W uruchomionym Gothicu zweryfikowano instalację, `ping`, menu, odczyt i operacje na zapisach testowych, rozmowę z Xardasem i odzyskanie sterowania. Trasę 22 segmentów WayNetu zweryfikowano na wcześniejszej DLL 0A74; nie powtarzano jej na finalnej DLL. SHA-256 DLL: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. Dla tej kompilacji nie wykonano benchmarku; wcześniejsze pomiary dotyczą wyłącznie starszego buildu. Ruch boczny pozostaje eksperymentalny. Wydanie ma status Pre-release.

## Kompilacja ze źródeł

Wymaga Visual Studio 2022 C++ Build Tools x86, Windows 10 SDK, CMake 3.24+, Ninja i Git. Dostosuj ścieżki narzędzi:

```powershell
git clone --recurse-submodules https://github.com/Scammers7531/ZenGin-DevBridge.git
cd ZenGin-DevBridge
git checkout v0.3.0
git submodule update --init --recursive
.\scripts\build.ps1 `
  -ToolchainRoot 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools' `
  -WindowsSdkRoot 'C:\Program Files (x86)\Windows Kits\10' `
  -CMakePath 'C:\Program Files\CMake\bin\cmake.exe' `
  -NinjaPath 'C:\Program Files\CMake\bin\ninja.exe'
```

Wynik: `build\g2a-release\ZenGinDevBridge.dll`. Skrypt nie instaluje DLL. Testy protokołu i klienta:

```powershell
pwsh -NoProfile -File .\tests\Invoke-MockProtocolTests.ps1
pwsh -NoProfile -File .\tests\Invoke-ClientLockTests.ps1
```

`Invoke-MockProtocolTests.ps1` czyta pliki źródłowe `src/*.ipp`, dlatego wymaga pełnego checkoutu repozytorium i nie uruchomi się z samego binarnego ZIP-a. Test blokady klienta korzysta z dołączonego klienta PowerShell i można go uruchomić z rozpakowanej paczki.

Testy runtime i sterowania wykonuj tylko w odizolowanej instalacji gry, po zakończeniu scen blokujących ruch. Szczegóły w [raporcie testów](docs/TESTBED-STATUS.md).

## Dokumentacja i licencja

- [Pełne API i konfiguracja](docs/API.md)
- [Lokalne informacje o kandydacie v0.4.0](RELEASE-NOTES.md) · [wersja angielska](RELEASE-NOTES.en.md)
- [Dziennik zmian](CHANGELOG.md)
- [Środowisko testowe i wyniki](docs/TESTBED-STATUS.md)
- [Licencja MIT](LICENSE) i [informacje o zależnościach](THIRD_PARTY_NOTICES.md)

Tagi i zasoby publicznego v0.3.0 pozostają niezmienione. Pobierz publiczną paczkę ze [strony v0.3.0](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0), a jej sumę sprawdź w [SHA256SUMS-v0.3.0.txt](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt). Kandydat v0.4.0 pozostaje lokalny i nie ma publicznego taga ani paczki.
