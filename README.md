[🇵🇱 Polski](README.md) | [🇬🇧 English](README.en.md)

# ZenGin DevBridge

Lokalny plugin diagnostyczny i automatyzacyjny dla **Gothic II: Noc Kruka (x86)**. Udostępnia dane działającego silnika ZenGin przez Union API, pozwalając modderom, skryptom i agentom AI obserwować świat gry oraz wykonywać kontrolowane testy rozgrywki. Komunikacja odbywa się przez lokalne pliki JSON; plugin nie otwiera portu sieciowego ani nie wysyła telemetrii.

**Najnowsze wydanie: v0.4.5 (Latest) · Windows x86 · protokół 1 · 79 komend API · licencja MIT.**

Wydanie v0.4.5 zachowuje wszystkie 79 komend v0.4.0. Operacje zmieniające stan wymagają osobnych uprawnień, domyślnie wyłączonych.

[Pobierz ZIP v0.4.5](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/ZenGinDevBridge-0.4.5-win32.zip) · [Informacje o wydaniu](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.4.5) · [SHA-256 ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/SHA256SUMS-v0.4.5.txt)

## Rozwój v0.5.0

Lokalny kandydat dodaje domyślnie wyłączoną konfigurację testową i profile postaci. Protokół pozostaje w wersji 1, a API obejmuje 80 komend. Aktualne dowody, sumy DLL i ograniczenia opisuje [macierz pokrycia v0.5.0](docs/V0.5.0-TEST-COVERAGE.md). [Walidacja historyczna](docs/V0.5.0-RUNTIME-VALIDATION.md) zachowuje wyniki wcześniejszej DLL. Szczegóły konfiguracji zawiera [instrukcja testowa](docs/TEST-SETUP.md).

## v0.4.5

Wydanie zachowuje protokół 1 i 79 komend API. Rozwija sterowanie walką, diagnostykę czasu wykonywania i obsługę zmian celu. Tryb adaptive pozostaje eksperymentalny. Skuteczna obrona i uniki nie są gwarantowane. Szczegóły i ograniczenia opisuje [RELEASE-NOTES.md](RELEASE-NOTES.md).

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
| Walka i automatyzacja (v0.4.0) | Diagnostyka walki i obrażeń, podstawowe działania bojowe, stan interaktywnych obiektów, pasywny odczyt triggerów oraz skrypty do sekwencji testowych i monitorowania procesu. |

Przykładowe zastosowania: diagnozowanie kolizji schodów i platform, sprawdzanie stanu NPC i zmiennych fabularnych, kontrolowanie działania WayNetu, porównywanie pozycji obiektów, rejestrowanie potwierdzonych obrażeń i uruchamianie powtarzalnych sekwencji diagnostycznych w instalacji testowej.

## Wymagania

- Windows 10 lub nowszy; Gothic II: Noc Kruka x86 z kompatybilnym Unionem.
- Zweryfikowano Gothic II 2.6 (fix) i Union 1.0M. Inne konfiguracje wymagają osobnych testów.
- Windows PowerShell 5.1 lub PowerShell 7 do klienta; route helper, runner sekwencji i watcher wymagają PowerShell 7.
- Gotowa DLL nie wymaga kompilatora, CMake, Ninja ani Git.

## Szybki start

1. Pobierz i rozpakuj [wydanie v0.4.5](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/ZenGinDevBridge-0.4.5-win32.zip).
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
- Chodzenie do przodu i dojście do celów potwierdzono na dokładnej DLL `897E0102`. Ruch `strafe_left/right` metodą zastępczą `lateral_heading_forward` przesunął postać odpowiednio 129,107/127,883 jednostki, ze zwolnieniem wejścia i odtworzeniem orientacji; osobne testy kierunkowe anulowane po 750 ms dały rzuty boczne −244,076/+188,760 i także przywróciły heading. Natywne `GAME_STRAFELEFT/RIGHT`, omijanie przeszkód i unik konkretnego ciosu pozostają niepotwierdzone.
- Rozpoczęcie rozmowy zależy od zwykłych warunków silnika i dostępności NPC. Na `C4873D82` i `0827D7B3` potwierdzono asynchroniczne `dialogue_advance` przez jedną klatkę AI i zmianę kwestii Orlana; rzeczywisty czas oczekiwania na następny wybór zależy od skryptu gry. Widok wyboru pory snu z łóżka jest klasyfikowany przez API dialogów jako widok związany z `PC_HERO`.
- Część skanów ma ograniczony budżet czasu i może zwrócić niepełne wyniki. Na `6DAC53FE` `trigger_search` znalazł 130 obiektów; `npc_inspect` zwrócił akcję, rutynę, stan AI i 15 callbacków percepcji. Dwa snapshoty Xardasa pokazały zmianę podstanu podczas czytania, bez zmiany akcji ani listy callbacków. Są to migawki, nie historia percepcji ani pełna kolejka nawigacji.
- API handlu używa `trade_state`/`trade_items` oraz `trade_transfer`, `trade_commit` i `trade_cancel`; na `6DAC53FE` sekwencja przeszła 23/23 z zatwierdzoną sprzedażą sztyletu i kupnem strzały. Drop/pickup przeszedł 5/5, cykl equip/draw/sheath/unequip 7/7, a interakcja z odblokowaną skrzynią potwierdziła zmianę stanu 0/0→1/1. Drzwi bez klucza zostały prawidłowo odrzucone; pozytywne otwarcie zamkniętego obiektu pozostaje niepotwierdzone. Anulowanie sprzedaży może nie być możliwe bez środków na transfer odwrotny. `lock_state` jest diagnostyczne; API nie wykonuje wytrycha.
- Kontroler walki jest ograniczoną maszyną stanów, nie autonomicznym graczem. Na dokładnej DLL `897E0102` w izolowanym Gothicu pokonał `YGOBBO_GREEN` (20→0 HP, 4 potwierdzone zdarzenia obrażeń, bohater 40/40 HP); osobne testy anulowania i timeoutu potwierdziły zwolnienie sterowania oraz kolejny ping. Parowanie i uniki konkretnych ciosów pozostają eksperymentalne i nie blokują v0.4.0.
- Route helper wykonuje `player_walk_to` dla punktów trasy i sprawdza stan po każdym osiągniętym odcinku, także przy `ObservationWindowMs=0`. Na dokładnej DLL `897E0102` w Gothicu bez teleportacji fizycznie osiągnięto wszystkie 23 punkty trasy do touchplate’u (9 430,636 jednostki, 78 214 ms) oraz osobną trasę 4/4 segmentów; każdy ruch zgłosił `input_released:true`. Testy helpera śmierci, nieprzytomności i utknięcia przechodzą, lecz tych awarii nie wymuszano w Gothicu. WayNet nie gwarantuje fizycznej przechodniości i nie ma automatycznego omijania przeszkód.
- Rejestrowanie zdarzeń jest częściowe. Na dokładnej DLL `897E0102` filtr zwrócił wyłącznie żądany typ, bufor 32 wpisów zgłosił `overflow:true` i 54 utracone rekordy, a interakcja touchplate’u zarejestrowała callback moba i movera. Potwierdzono wybrane rodziny, nie pełne pokrycie. Brak wpisu nie dowodzi, że zdarzenie nie zaszło.
- Watcher na dokładnej DLL `897E0102` poprawnie wykrył proces, sondy API i jego zakończenie. W osobnym runtime ładowanie własnego slotu 10 zajęło 20 024 ms; watcher sklasyfikował 8 próbek jako `loading_or_transition_observed`, odnotował jeden timeout `ping` po 6 264 ms i późniejszy powrót odpowiedzi. Timeout zbiegł się z ładowaniem i nie potwierdza zawieszenia gry. Benchmark tej DLL objął dwie bezczynne sesje bez pluginu i dwie z pluginem, 45 odczytów i 45 podczas rejestrowania zdarzeń oraz jedną aktywną walkę; krótkie próbki CPU są szumne, FPS i czas klatki nie były dostępne.

## Wydanie v0.4.0

Wydanie zachowuje 57 dotychczasowych komend i protokół 1, dodając 22 nazwy: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search` i `trigger_inspect`. Test mock protokołu sprawdził routing wszystkich 79 nazw, lecz nie dowodzi semantycznego działania wszystkich funkcji w silniku. Na bieżącej DLL x86 Release `897E0102` (SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`) w Gothicu potwierdzono pokonanie Goblina, cykl ekwipunku 7/7, drop/pickup 5/5, kupno i sprzedaż w sekwencji 23/23, a w oddzielnym przebiegu rollback anulowanego zakupu i zwrot złota. Po `trade_cancel` widok handlu się zamknął; test transferu bez ponownego otwarcia widoku odrzucono i nie zalicza się go jako dowodu dalszego handlu. Fizyczna trasa 23/23 do touchplate’u aktywowała mover, a zdarzenia, filtrowanie i przepełnienie bufora zostały zaobserwowane na tej samej DLL. Rzeczywista praca z kluczem, CodeMasterem, szerszymi zmianami AI i natywne boczne wejście silnika nie są potwierdzone. Automatyczny routing 79/79 nie dowodzi semantycznego działania wszystkich komend. Wydanie zostało opublikowane jako v0.4.0.

Nowe narzędzia to `Invoke-DevBridgeTestSequence.ps1`, `Invoke-DevBridgeRoute.ps1` i `Watch-DevBridgeSession.ps1`. Sekwencje przyjmują ograniczone pliki JSON z asercjami; komendy zmieniające stan wymagają `-AllowMutations`. Route helper domyślnie planuje bez ruchu; wykonanie wymaga `-Execute -AllowControl` oraz lokalnego `allow_player_control:true`.

```powershell
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot $gameRoot -ValidateOnly
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeRoute.ps1 -Start 'WP_START' -Target 'WP_TARGET' -GameRoot $gameRoot -PlanOnly
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30 -ProbeApi
```

Pełne szczegóły wydania, zakres testów, benchmark oraz SHA-256 DLL i ZIP zawierają [informacje o wydaniu](RELEASE-NOTES.md) i [raport testbedu](docs/TESTBED-STATUS.md). Bieżąca skompilowana DLL x86 z 2026-12-05 ma SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770` i 79 komend API. Na tej DLL w Gothicu potwierdzono walkę i pokonanie Goblina, handel kupno/sprzedaż oraz rollback anulowanej transakcji, wyposażenie, wyrzucenie/podniesienie przedmiotu, fizyczne trasy, interakcję touchplate’u i skutek movera, obserwację NPC, filtrowanie/przepełnienie zdarzeń oraz watcher procesu. Zakres tych testów nie oznacza potwierdzenia wszystkich wariantów zachowania silnika: brak pozytywnego testu zamka z kluczem, aktywacji CodeMastera, pełnej historii AI lub dziennika, tras po śmierci/utknięciu ani zewnętrznego strumienia live logów. Dodatkowe ustalenia i jawne ograniczenia są w raportach PL/EN. Wydanie v0.4.0 i paczka są dostępne z linków powyżej.

## Publiczne wydanie v0.3.0

Wydanie dodaje 26 komend API przy zachowaniu 31 dotychczasowych komend i protokołu 1. Rozszerza stan gry poza światem, niezależną od języka obsługę menu, odczyt i bezpieczne zarządzanie zapisami, dialogi i ich historię, interakcje ze światem i ekwipunkiem oraz ograniczony bufor zdarzeń runtime. Zawiera narzędzia PowerShell do tworzenia i porównywania snapshotów przed i po wczytaniu.

Zmiany stanu wymagają osobnych uprawnień, domyślnie wyłączonych. Test protokołu z klientem z paczki zaliczył wszystkie 57 nazw komend, pola payloadu, typy JSON, potwierdzenie slotu, termin żądania, anulowanie i kolejny `ping`. Test mock sprawdza akceptację i routing komend, nie pełne działanie wszystkich 57 funkcji w silniku. Siedem kontroli zgodności wykonano klientem z ZIP-a; osobny test blokady sprawdził współbieżną pracę klientów. W uruchomionym Gothicu zweryfikowano instalację, `ping`, menu, odczyt i operacje na zapisach testowych, rozmowę z Xardasem i odzyskanie sterowania. Trasę 22 segmentów WayNetu zweryfikowano na wcześniejszej DLL 0A74; nie powtarzano jej na finalnej DLL. SHA-256 DLL: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. Dla tej kompilacji nie wykonano benchmarku; wcześniejsze pomiary dotyczą wyłącznie starszego buildu. Ruch boczny pozostaje eksperymentalny. Wydanie ma status Pre-release.

## Kompilacja ze źródeł

Wymaga Visual Studio 2022 C++ Build Tools x86, Windows 10 SDK, CMake 3.24+, Ninja i Git. Dostosuj ścieżki narzędzi:

Skrypt kompilacji i testy `tests/Invoke-*.ps1` sprawdzają wcześniej wolne miejsce na używanych woluminach. Domyślny próg to 2 GiB; można go zmienić przez `DEVBRIDGE_MIN_FREE_GIB`. Test `tests/cloud/Invoke-CombatCoreTests.sh` ma analogiczny próg w KiB przez `DEVBRIDGE_MIN_FREE_KIB`. Kontrola zatrzymuje operację przed konfiguracją/buildem lub utworzeniem fixture, jeśli przestrzeni jest za mało.

```powershell
git clone --recurse-submodules https://github.com/Scammers7531/ZenGin-DevBridge.git
cd ZenGin-DevBridge
git checkout v0.4.0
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

- [Pokrycie testowe v0.5.0](docs/V0.5.0-TEST-COVERAGE.md)


- [Pełne API i konfiguracja](docs/API.md)
- [Informacje o wydaniu v0.4.0](RELEASE-NOTES.md) · [wersja angielska](RELEASE-NOTES.en.md)
- [Dziennik zmian](CHANGELOG.md)
- [Środowisko testowe i wyniki](docs/TESTBED-STATUS.md)
- [Backlog dalszego rozwoju](docs/ROADMAP.md)
- [Licencja MIT](LICENSE) i [informacje o zależnościach](THIRD_PARTY_NOTICES.md)

Poprzednie wydania, w tym v0.3.0, pozostały nienaruszone. Paczki i informacje o v0.4.0 są dostępne przez linki wydania powyżej.
