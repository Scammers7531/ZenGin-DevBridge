[🇵🇱 Polski](API.md) | [🇬🇧 English](API.en.md)

# Plikowe API DevBridge

Wersja protokołu: **1**. Jest to lokalny protokół plikowy obsługujący jedno żądanie naraz. Plugin odczytuje żądania w ramach hooka renderującego Gothica; nie otwiera portu sieciowego.

Wydanie v0.4.0 zachowuje 57 komend v0.3.0 i dodaje 22, łącznie 79. Macierz dokumentuje osobne dowody runtime dla 51 komend; routing mock 79/79 nie oznacza semantycznego przetestowania wszystkich komend w Gothicu. Ograniczenia i wyniki przypisane do konkretnych kompilacji opisuje [raport testbedu](TESTBED-STATUS.md).

## Pliki wymiany

Domyślnym katalogiem wymiany jest `<game-root>\ZenGinDevBridge`. Lokalna konfiguracja może wskazać inną pojedynczą nazwę katalogu względem katalogu głównego gry.

| Plik | Przeznaczenie |
| --- | --- |
| request.json | Jeden obiekt żądania UTF-8, zapisywany przez klienta atomowo. |
| response.json | Odpowiedź na pasujące żądanie. Klient musi porównać `id`. |
| cancel.<id> | Pusty znacznik informujący plugin, by przerwał obsługę tego żądania. |
| plugin-heartbeat.json | Wersja pluginu i protokołu, status hooka oraz poprawność konfiguracji. |
| diagnostics.jsonl | Dziennik dopisywanych kodów błędów, z `id` i komendą, jeśli są dostępne; bez ścieżek do pliku wykonywalnego ani katalogu roboczego. |
| client.lock | Blokada tworzona na wyłączność przez dołączonego klienta PowerShell; zawiera identyfikator jej właściciela. |

Wysyłaj jedno żądanie naraz. Plugin sprawdza identyfikator żądania przed użyciem go w nazwie pliku anulowania. Żądania większe niż 64 KiB są odrzucane. Plugin publikuje odpowiedzi przez atomową podmianę pliku tymczasowego. Po błędzie zapisu odpowiedzi ponawia jej publikację bez ponownego wykonania komendy.

`client.lock` koordynuje wyłącznie równoległe uruchomienia dołączonego klienta PowerShell. Klient usuwa plik tylko wtedy, gdy sam go utworzył i nadal zawiera on jego identyfikator. Plugin ani zewnętrzni klienci protokołu nie używają tej blokady, więc powinni samodzielnie serializować żądania. Jeśli klient zakończy się awaryjnie i pozostawi plik blokady, przed usunięciem go ręcznie upewnij się, że żaden klient DevBridge nie działa.

### Porównanie wyników sekwencji (v0.8.0)

`tests/Compare-DevBridgeSequenceResults.ps1 -BeforePath a.json -AfterPath b.json [-ReportPath r.json] [-DurationToleranceMs N]` porównuje dwa pliki wyników z `Invoke-DevBridgeTestSequence.ps1 -ResultPath` (np. dwa buildy wtyczki). Raportuje regresje (`PASS` → inny status), poprawki, inne zmiany statusu, dodane i usunięte kroki oraz wolniejsze kroki; nie łączy się z grą. Kod wyjścia 1 oznacza co najmniej jedną regresję (także `PASS` → `UNAVAILABLE`).

### Klient PowerShell

Dołączony klient działa w Windows PowerShell 5.1 i PowerShell 7; skrypty testowe wymagają PowerShell 7 (pwsh). Parametr -SaveJsonPath zapisuje całą odpowiedź JSON. Parametr -ExportCsvPath eksportuje wiersze results tylko dla raycast_batch i surface_grid.

    $client = '.\client\powershell\Query-DevBridge.ps1'
    $gameRoot = 'C:\Games\Gothic II'
    $payload = @{ default_flags = 1058; probes = @(@{ start = @(100, 1000, 200); direction = @(0, -1500, 0) }) } | ConvertTo-Json -Depth 4 -Compress
    & $client -GameRoot $gameRoot -Command raycast_batch -PayloadJson $payload -SaveJsonPath '.\raycasts.json' -ExportCsvPath '.\raycasts.csv'

## Koperta żądania

    {
      "id": "agent-0001",
      "command": "ping",
      "protocol_version": 1,
      "expires_at_unix_ms": 1795700000000
    }

- `id`: wymagane; 1–80 znaków ASCII: litery, cyfry, kropka, podkreślenie lub łącznik. Same wartości `.` i `..` są niedozwolone.
- `command`: wymagane; od 1 do 64 bajtów tekstu UTF-8, bez znaku NUL. Nieznana, ale poprawna składniowo nazwa otrzymuje odpowiedź `unknown_command`.
- `protocol_version`: opcjonalne dla starszych klientów; jeśli go brakuje, żądanie jest traktowane jako wersja 1. Inna wersja powoduje błąd `protocol_version_unsupported`.
- `expires_at_unix_ms`: zalecany bezwzględny termin w milisekundach Unix. Maksymalny akceptowany czas do wygaśnięcia wynosi 180 sekund. Starsze klienty mogą pominąć to pole; plugin użyje wtedy czasu modyfikacji pliku żądania i limitu wieku wynoszącego 120 sekund.

Przy przyjmowaniu żądania plugin najpierw odrzuca przekroczony termin jako `timeout`. Po rozpoczęciu obsługi sprawdza anulowanie i termin na punktach kontrolnych; operacje sterowania bohaterem mają dodatkowe kody zakończenia opisane niżej. Klient może utworzyć `cancel.<id>`; plugin sprawdza go na bezpiecznych punktach kontrolnych, między innymi podczas skanowania wieloklatkowego. Jeśli znacznik i termin zostaną zauważone w tej samej kontroli, pierwszeństwo ma `cancelled`. Anulowanie nie przerywa natychmiast trwającego wywołania silnika. `camera_restore` nie reaguje na znacznik anulowania, ale żądanie musi nadal mieć poprawną kopertę i nieprzekroczony termin.

Dołączony klient po osiągnięciu własnego limitu czasu zapisuje znacznik tylko wtedy, gdy `request.json` nadal zawiera jego `id`, a następnie czeka do trzech sekund na odpowiedź. Nie usuwa aktywnego żądania. Jeśli nie otrzyma potwierdzenia w tym czasie, kończy pracę z błędem i pozostawia stan plików do sprawdzenia; nie wysyłaj kolejnego żądania, dopóki poprzednie nie zostanie obsłużone lub ręcznie wyjaśnione.

## Koperta odpowiedzi i błędy

Każda odpowiedź zawiera `id`, `command`, `protocol_version`, `plugin_version` i `ok`. Odpowiedź błędu zawiera również:

    {
      "ok": false,
      "error_code": "world_not_ready",
      "error": "no world is currently loaded"
    }

Starsze pole tekstowe `error` jest zachowane. Klient powinien podejmować decyzje na podstawie `error_code`.

| Kod błędu | Znaczenie |
| --- | --- |
| invalid_request | Nieprawidłowe pole żądania, typ, zakres, wektor, flaga lub termin. Używany dla poprawnie odczytanej koperty; część błędów strukturalnych nie otrzymuje odpowiedzi — zobacz niżej. |
| protocol_version_unsupported | Żądana wersja protokołu nie jest obsługiwana; odpowiedź zawiera `supported_protocol_versions`. |
| request_file_error | Plugin nie może odczytać czasu modyfikacji pliku dla starszego żądania bez `expires_at_unix_ms`. |
| timeout | Termin żądania minął przed rozpoczęciem lub zakończeniem obsługi. |
| cancelled | Plugin zauważył `cancel.<id>` na punkcie kontrolnym; przy tej kontroli anulowanie ma pierwszeństwo przed wygaśnięciem. |
| world_not_ready | Świat gry lub wymagany parser nie jest dostępny. |
| world_changed | Świat zmienił się podczas skanowania wieloklatkowego; częściowe wyniki odrzucono. |
| capability_disabled | Komenda zmieniająca stan lub korzystająca z konfiguracji jest wyłączona albo nie została skonfigurowana. |
| unknown_command | Nazwa komendy nie jest obsługiwana. |
| unsupported_scenario | Nazwa scenariusza nie występuje w lokalnej mapie `scenario_dispatch.scenarios`. |
| scan_failed | Ogólny błąd wykonania `raycast_batch` lub `surface_grid`; szczegóły są w `error`. |
| parser_unavailable | Parser Daedalusa jest niedostępny podczas obsługi scenariusza. |
| configured_symbol_missing | Skonfigurowanej nazwy symbolu nie znaleziono w parserze Daedalusa. |
| configured_symbol_unavailable | Parser znalazł symbol, ale nie zwrócił dostępnego obiektu symbolu. |
| configured_symbol_type_mismatch | Symbol skonfigurowany do odczytu lub zapisu nie jest skalarną zmienną całkowitą Daedalusa. |
| configured_symbol_not_writable | Symbol kolejki scenariuszy jest stałą i nie można do niego zapisać. |
| scenario_queue_busy | Skonfigurowany symbol kolejki ma już niezerową wartość, więc poprzednie żądanie nie zostało jeszcze odebrane. |
| camera_unavailable | Kamera lub jej VOb nie są dostępne. |
| target_vob_not_found | Nie znaleziono VOba wskazanego przez `target_vob` w `camera_set`. |
| internal_error | Nieoczekiwany wyjątek pluginu; sprawdź `diagnostics.jsonl`. |

### Odrzucenia bez `response.json`

Plugin publikuje odpowiedź tylko wtedy, gdy potrafi odczytać poprawny obiekt JSON z bezpiecznym `id` i `command`. Uszkodzony JSON, brak tekstowego `id` lub `command` są odnotowywane jako `malformed_request`. Nieprawidłowy format `id` albo puste `command`, ponad 64 bajty UTF-8 lub zawierające NUL są rejestrowane jako `invalid_request_identity`. W obu przypadkach żądanie jest odrzucane bez odpowiedzi. Nieznana nazwa komendy, która spełnia ograniczenia składni, zwraca `unknown_command`. Plik większy niż 64 KiB jest rejestrowany jako `request_too_large` i usuwany.

Błędy dostępu do katalogu lub plików (`exchange_directory_unavailable`, `request_file_unavailable`, `request_open_failed`) oraz błędy publikacji odpowiedzi (`response_write_failed`, `response_request_mismatch`) również mogą oznaczać brak nowej odpowiedzi. Przy błędzie publikacji plugin ponawia zapis, jeśli nadal obsługuje to samo żądanie. Zawsze sprawdzaj zgodność `id` w `response.json` i w razie problemu analizuj `diagnostics.jsonl`; znajdujący się tam wcześniejszy plik odpowiedzi nie jest potwierdzeniem bieżącego żądania.

### Kody diagnostyczne w `diagnostics.jsonl`

Każdy kod błędu zwrócony w `error_code` jest również zapisywany diagnostycznie. Poniższe kody dotyczą warstwy plików, hooka lub heartbeat i same w sobie nie są odpowiedzią protokołu:

| Kod diagnostyczny | Znaczenie |
| --- | --- |
| exchange_directory_unavailable | Plugin nie może utworzyć ani uzyskać dostępu do katalogu wymiany. |
| request_file_unavailable | Nie można sprawdzić pliku żądania. |
| request_open_failed | Nie można otworzyć pliku żądania; plugin może ponowić próbę przy następnym odpytywaniu. |
| request_too_large | Żądanie przekracza 64 KiB; plik jest usuwany bez odpowiedzi. |
| malformed_request | JSON lub koperta bez poprawnych tekstowych pól `id` i `command` są nieprawidłowe; plik jest odrzucany bez odpowiedzi. |
| invalid_request_identity | `id` nie spełnia wzorca albo `command` jest puste, dłuższe niż 64 bajty UTF-8 lub zawiera NUL; plik jest odrzucany bez odpowiedzi. |
| protocol_version_unsupported | Nieobsługiwana wersja protokołu; poza wpisem diagnostycznym klient otrzymuje odpowiedź z `error_code`. |
| response_write_failed | Publikacja odpowiedzi nie powiodła się; plugin ponawia zapis dla aktywnego żądania. |
| response_request_mismatch | `request.json` nie zawiera już obsługiwanego `id`; plugin nie publikuje nieaktualnej odpowiedzi. |
| heartbeat_write_failed | Nie udało się zapisać tymczasowego pliku heartbeat. |
| heartbeat_publish_failed | Nie udało się opublikować pliku heartbeat. |
| heartbeat_error | Nieoczekiwany wyjątek podczas tworzenia heartbeat. |
| render_hook_processing_error | Nieoczekiwany wyjątek poza obsługą pojedynczego żądania w hooku renderującym. |

## Możliwości

ping zwraca wersje pluginu i protokołu, informację world_ready oraz capabilities. Pole read_only opisuje komendy obserwacyjne; mutating podaje dostępność operacji zmieniających stan. Wartość true oznacza, że możliwość jest włączona lub skonfigurowana, ale nie gwarantuje dostępności świata, kamery ani celu w chwili wywołania. player_control w grupie mutating jest flagą zbiorczą, a nie komendą.

Przykładowa odpowiedź przy domyślnej konfiguracji:

    {
      "plugin": "ZenGinDevBridge",
      "plugin_version": "0.4.0",
      "protocol_version": 1,
      "world_ready": true,
      "capabilities": {
        "read_only": {
          "ping": true,
          "vob": true,
          "raycast": true,
          "raycast_batch": true,
          "surface_grid": true,
          "camera_get": true,
          "vob_search": true,
          "vob_hierarchy": true,
          "npc_search": true,
          "npc_inspect": true,
          "player_state": true,
          "player_collision": true,
          "waypoint_search": true,
          "waypoint_inspect": true,
          "waynet_local_graph": true,
          "waynet_nearest": true,
          "waynet_check": true,
          "waynet_route": true,
          "daedalus_search": true,
          "daedalus_read": true,
          "mover_inspect": true,
          "monitor": true,
          "screenshot": true,
          "scenario_status": false
        },
        "mutating": {
          "camera_set": false,
          "scenario_start": false,
          "player_teleport": false,
          "player_turn": false,
          "player_move": false,
          "player_walk_to": false,
          "player_control": false,
          "camera_restore": true
        },
        "config_valid": true,
        "camera_control_enabled": false,
        "player_control_enabled": false,
        "scenario_dispatch_enabled": false
      }
    }

## Komendy

### ping

Nie wymaga dodatkowych pól. Zwraca tożsamość i wersję pluginu, `world_ready`, pole `stage` zachowane dla starszych klientów oraz możliwości.

### vob

    {"command":"vob","name":"PC_HERO"}

Zwraca `found`; jeśli VOb został znaleziony, odpowiedź zawiera także `name`, `class`, `matrix`, `bbox3d_min`, `bbox3d_max`, flagi kolizji i `collision_object_present`.

### raycast

    {"command":"raycast","start":[100,1000,200],"direction":[0,-1500,0],"flags":1058}

`start` i `direction` to skończone wektory `[x,y,z]`, których składowe bezwzględne nie przekraczają 10 000 000. `flags` jest liczbą całkowitą z zakresu 0–32 767. Wynik zawiera informację `hit`, długość promienia, pozycję/wysokość/normalną trafienia, rodzaj geometrii oraz — jeśli są dostępne — dane materiału i VOba.

Współrzędne są pozycjami świata Gothic w surowych jednostkach silnika; plugin nie przelicza ich na metry. Osie X i Z leżą poziomo, a Y jest osią pionową. direction jest wektorem przesunięcia, nie wektorem jednostkowym: koniec promienia to start + direction, a długość wynika z długości tego wektora. flags jest maską bitową przekazywaną do zCWorld::TraceRayNearestHit:

| Wartość | Flaga |
| ---: | --- |
| 1 | zTRACERAY_VOB_IGNORE_NO_CD_DYN |
| 2 | zTRACERAY_VOB_IGNORE |
| 4 | zTRACERAY_VOB_BBOX |
| 8 | zTRACERAY_VOB_OBB |
| 16 | zTRACERAY_STAT_IGNORE |
| 32 | zTRACERAY_STAT_POLY |
| 64 | zTRACERAY_STAT_PORTALS |
| 128 | zTRACERAY_POLY_NORMAL |
| 256 | zTRACERAY_POLY_IGNORE_TRANSP |
| 512 | zTRACERAY_POLY_TEST_WATER |
| 1024 | zTRACERAY_POLY_2SIDED |
| 2048 | zTRACERAY_VOB_IGNORE_CHARACTER |
| 4096 | zTRACERAY_FIRSTHIT |
| 8192 | zTRACERAY_VOB_TEST_HELPER_VISUALS |
| 16384 | zTRACERAY_VOB_IGNORE_PROJECTILES |

Wartość 1058 łączy zTRACERAY_VOB_IGNORE (2), zTRACERAY_STAT_POLY (32) i zTRACERAY_POLY_2SIDED (1024).

### raycast_batch

    {
      "command":"raycast_batch",
      "default_flags":1058,
      "probes":[
        {"start":[100,1000,200],"direction":[0,-1500,0]},
        {"start":[120,1000,200],"direction":[0,-1500,0],"flags":1058}
      ]
    }

Przyjmuje od 1 do 256 próbek. Plugin wykonuje maksymalnie 16 raycastów na klatkę i zwraca wyniki w tej samej kolejności.

### surface_grid

    {
      "command":"surface_grid",
      "center":[100,1000,200],
      "radius_x":20,
      "radius_z":20,
      "spacing":20,
      "down_range":2000,
      "include_bbox":false
    }

Wartości `radius_x` i `radius_z` mieszczą się w zakresie 0–5 000, `spacing` w zakresie 10–5 000, a `down_range` w zakresie 10–100 000. Wygenerowana siatka jest ograniczona do 121 próbek. Plugin obsługuje maksymalnie 3 próbki na klatkę. Każdy wiersz porównuje raycasty do geometrii wizualnej, świata statycznego i dynamicznych VObów oraz odczyty podłoża, wody i sufitu dla gracza. `include_bbox` dodaje raycast do bounding boxa VOba.

`surface_grid` i `character_support` dostarczają pomiary geometrii oraz bieżący odczyt obiektu kolizji gracza. Nie symulują chodzenia postaci: nie przewidują trasy, przechodzenia po schodach, skoków, animacji ani reakcji AI. Używaj ich do diagnostyki powierzchni i kolizji, nie jako testu pełnej przechodniości lub nawigacji.

### camera_get

Nie wymaga dodatkowych pól. Odczytuje transformacje kamery, dane jej VOba oraz — jeśli są dostępne — tryb i flagi AI kamery.

### camera_set — komenda zmieniająca stan, domyślnie wyłączona

    {"command":"camera_set","position":[100,300,400],"look_at":[0,100,0]}

Podaj `look_at` jako skończony wektor albo `target_vob` jako nazwę VOba. Pierwsza zmiana zapisuje pierwotną transformację i flagi AI kamery. Kolejne aktualizacje zachowują ten sam punkt przywracania. Plugin stosuje transformację tylko wtedy, gdy aktywne pozostają ten sam świat i ta sama kamera. Po osiągnięciu celu wywołaj `camera_restore`.

### camera_restore — komenda przywracania

Nie wymaga dodatkowych pól i jest dostępna nawet wtedy, gdy sterowanie kamerą jest wyłączone. Żądanie nadal musi mieć poprawną kopertę i nieprzekroczony termin. Odpowiedź podaje `restored`, `camera_ai_restored` i `world_matched`. Transformacja jest przywracana tylko wtedy, gdy nadal aktywne są ten sam świat, kamera i VOb kamery, które zapisano przy pierwszym `camera_set`. Flagi AI są przywracane osobno, jeżeli pierwotny obiekt AI kamery nadal istnieje. Przy braku nadpisania albo po zmianie/niedostępności obiektów odpowiednie pola mają wartość `false`; punkt przywracania zostaje wtedy skasowany i nie można ponowić tej próby. Zmiana świata powoduje bezpieczne odrzucenie zapisanego punktu bez dereferencji starych wskaźników.

### scenario_start — komenda zmieniająca stan, domyślnie wyłączona

    {"command":"scenario_start","scenario":"example_step"}

Wysyłanie scenariusza działa tylko po lokalnym włączeniu i skonfigurowaniu. Plugin zapisuje skonfigurowaną liczbę całkowitą do wskazanego symbolu Daedalusa; nie wywołuje funkcji parsera z hooka renderującego. Wartość musi mieścić się w zakresie 1–32 767. Nazwa scenariusza jest kluczem lokalnego mapowania i nie jest wbudowana w publiczny plugin.

Plugin zapamiętuje ostatnią wysłaną parę nazwy i identyfikatora scenariusza w bieżącym świecie. Ponowne wysłanie tej samej pary zwraca `ok: true` oraz `already_dispatched: true`, ale nie zapisuje jej ponownie do symbolu kolejki — nawet jeśli mod zdążył już wyzerować ten symbol. Ponowienie będzie możliwe po skutecznym wysłaniu innego scenariusza albo po zmianie świata. Ten mechanizm chroni przed przypadkowym powtórzeniem, ale oznacza, że ponowne uruchomienie tego samego scenariusza w tym samym świecie wymaga zaplanowanego resetu poprzez inny scenariusz lub zmianę świata.

### scenario_status — odczyt oparty na konfiguracji

Nie wymaga dodatkowych pól. Odczytuje skonfigurowane symbole całkowitoliczbowe Daedalusa. Odpowiedź zawiera obiekt `scenario_status` oraz jego płaskie aliasy zgodne z lokalnie skonfigurowanymi kluczami, dzięki czemu istniejące klienty testowe mogą zachować oczekiwane pola odpowiedzi.

## Komendy dodane w v0.2.0

Ta sekcja opisuje komendy publicznego wydania [v0.2.0 (Pre-release)](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.2.0). Protokół pozostaje w wersji 1; dotychczasowe komendy zachowują swoje formaty.

### Wyszukiwanie VObów

    {"command":"vob_search","name_contains":"CHEST","class_contains":"zCVob","center":[0,0,0],"radius":5000,"sort_by":"distance","limit":25,"offset":0,"scan_limit":20000}

Filtry opcjonalne: name_exact, name_contains i class_contains. Pozycję odniesienia podaj przez center albo center_vob, nigdy jednocześnie. radius (0–100000) wymaga punktu odniesienia; sort_by obsługuje tylko distance. limit ma zakres 1–100, offset 0–100000, a scan_limit 1–200000. Skan pojedynczego żądania ma wewnętrzny limit 15 ms. Wynik zawiera results, nodes_scanned, total_vobs, scan_truncated i scan_time_limited. offset stronicuje dopasowania z bieżącego skanu; API nie udostępnia kursora do wznowienia skanu przerwanego limitem czasu.

### Hierarchia VOba

Puste tablice ancestors i children oznaczają, że dla poprawnego węzła celu bieżący świat nie zwrócił relacji z przodkami lub dziećmi. Nie jest to błąd żądania ani dowód, że cały świat nie ma hierarchii.

    {"command":"vob_hierarchy","name":"PC_HERO","children_depth":3,"max_nodes":128}

name wskazuje dokładny VOb. children_depth ma zakres 0–8 (domyślnie 2), max_nodes 1–256 (domyślnie 64). Odpowiedź zawiera target, ancestors, children, children_nodes_scanned i children_truncated. Liczba przodków jest ograniczona do 64.

### Wyszukiwanie i inspekcja NPC

    {"command":"npc_search","name_contains":"GUARD","instance_contains":"MIL","guild_contains":"GUARD","center_vob":"PC_HERO","radius":5000,"limit":25,"offset":0,"scan_limit":20000}

npc_search filtruje po name_contains, instance_contains i guild_contains. Wyniki zawierają bieżący, niepowtarzalny `vob_id`, którego używają komendy interakcji. center albo center_vob uruchamia sortowanie wyników według odległości; radius (0–100000) wymaga jednego z tych pól. limit 1–100, offset 0–100000, scan_limit 1–200000; filtr ma najwyżej 128 znaków. Skan ma limit czasu 15 ms. Odpowiedź sygnalizuje częściowy skan polami scan_truncated i scan_time_limited.

    {"command":"npc_inspect","name":"NPC_VOB_NAME","inventory_limit":8}

npc_inspect przyjmuje nazwę VOba NPC i inventory_limit 0–16 (domyślnie 8). Zwraca dostępne informacje o instancji, pozycji i orientacji, zdrowiu, stanie życia, gildii, AI, rutynie i bieżącej czynności, celu ruchu, walce, waypointcie, animacji, dialogu, percepcji i ekwipunku. Informacje opcjonalne są pomijane albo oznaczane jako niedostępne; plugin nie wyprowadza ich z przypuszczeń.

Opcjonalne `include_dialogue_infos:true` (v0.6.0, tylko odczyt) dodaje `dialogue_infos`: listę wpisów Daedalus `oCInfo` zarejestrowanych dla instancji NPC (`name`, `nr`, `important`, `permanent`, `trade`, `told`, `description`, `condition_function`, `information_function`) wraz z `total`, `told` i `truncated`; `dialogue_info_limit` ma zakres 1–256 (domyślnie 64). Funkcje warunków nie są wykonywane (`conditions_evaluated:false`), więc lista pokazuje, co istnieje i co zostało powiedziane, a nie które opcje są teraz dostępne.

```json
{"command":"npc_inspect","name":"NPC_VOB_NAME","include_dialogue_infos":true,"dialogue_info_limit":64}
```

Obiekt `perception` zawiera surowe pola `active_raw`, `active_time_raw` i `active_delta_raw` z `oCNpc` oraz `registered_callbacks`: listę identyfikatorów `NPC_PERC_*`, dla których `HasPerception` zwraca prawdę, wraz z surowym `function_id` z `GetPerceptionFunc`. `registered_count` podaje liczbę takich wpisów. `player_state` zwraca ten sam obiekt dla bohatera. Są to pola i rejestr callbacków silnika, nie historia zdarzeń percepcji, lista ostatnio zauważonych obiektów ani dowód wywołania funkcji skryptowej.

W obiekcie `dialogue` pole `active` oznacza udział NPC w aktywnym menedżerze dialogów albo w widocznym widoku rozmowy. `participant_link_active` osobno pokazuje, czy `talkOther` wskazuje inną postać; samo takie powiązanie nie dowodzi trwającej rozmowy. `manager_active` i `conversation_view_visible` ujawniają źródła potwierdzenia.

### Stan bohatera i diagnostyka kolizji

player_state nie wymaga dodatkowych pól. Zwraca te same grupy informacji o bohaterze co npc_inspect, flagę player, dostępne parametry oCAIPlayer (ruch, prędkość, wysokość stóp i głowy, kontakt z podłożem, spadanie i poślizg), collision_support oraz pomocniczy ground_probe.

player_collision nie wymaga dodatkowych pól. Zwraca odczyt character_support, cztery raycasty przeszkód: przód i tył po 180 jednostek, lewo i prawo po 140 jednostek, oraz dostępny stan ruchu i kolizji. W odpowiedzi full_character_simulation ma wartość false: są to odczyty silnika i sondy, a nie pełna symulacja kolizji ani dowód, że postać może przejść daną trasą.

### WayNet

    {"command":"waypoint_search","name_contains":"WP","limit":64,"offset":0}

waypoint_search przyjmuje name_contains i/lub dokładne name; limit ma zakres 1–256, offset 0–100000. waypoint_inspect wymaga dokładnego name. Obie odpowiedzi opisują pozycję waypointa i jego dostępne połączenia.

    {"command":"waynet_nearest","position":[0,0,0]}

Alternatywnie waynet_nearest przyjmuje nazwę VOba w polu vob. waynet_local_graph wymaga center (nazwy waypointa), a opcjonalnie przyjmuje depth 0–8 (domyślnie 2) i max_nodes 1–256 (domyślnie 64). waynet_check przyjmuje component_scan_limit 1–100000 (domyślnie 100000); raportuje liczbę punktów i krawędzi, odizolowane punkty, krawędzie bez celu oraz próbkę słabo spójnych składowych. Listy próbek są ograniczone.

    {"command":"waynet_route","start":"WP_START","target":"WP_END","max_nodes":20000}

waynet_route wykonuje ograniczony algorytm Dijkstry po krawędziach WayNetu. Używa dodatniego kosztu krawędzi, a gdy go brak, odległości euklidesowej między punktami. max_nodes ma zakres 1–100000. Odpowiedź jawnie zwraca algorithm i physical_walkability_verified:false. Trasa grafowa nie jest wynikiem nawigacji AI ani gwarancją przejścia w świecie.

Tryb planera (v0.5.5, eksperymentalny): opcjonalne `alternatives` (1–5) zwraca do tylu różnych tras w tablicy `alternatives` (kolejne trasy powstają przez karanie krawędzi użytych wcześniej; `cost` to rzeczywisty koszt, a `overlap_with_primary` udział wspólnych krawędzi), a `avoid_waypoints` (do 64 nazw) wyklucza wskazane punkty z planowania z wyjątkiem startu i celu. Bez tych pól działa dotychczasowy algorytm i odpowiedź nie zmienia się. W trybie planera `algorithm` ma wartość `Dijkstra over WayNet edges (portable planner)`, a `physical_walkability_verified` pozostaje `false`.

```json
{"command":"waynet_route","start":"WP_START","target":"WP_END","alternatives":3,"avoid_waypoints":["WP_BLOCKED"]}
```

### Odczyt Daedalusa i inspekcja movera

daedalus_read może odczytywać także stałe. Zmienne klasowe zwracają wyłącznie metadane z value_available:false, ponieważ klasa wymaga aktywnego kontekstu instancji. Odczyt tablic obejmuje tylko zakres wskazany przez start_index i count.

    {"command":"daedalus_search","name_contains":"TEST","limit":64,"offset":0,"scan_limit":20000}

daedalus_search zwraca metadane symboli; limit 1–256, offset 0–100000, scan_limit 1–100000, filtr do 128 znaków. Skan jest ograniczony do 15 ms. daedalus_read wymaga symbol i opcjonalnie przyjmuje start_index 0–4095 oraz count 1–256. Odczyt obejmuje int, float i string, również tablice w żądanym zakresie. Ciągi są obcinane po 4096 bajtach. Typy nieobsługiwane oraz zmienne klasowe otrzymują value_available:false i value_reason. Plugin nie zapisuje dowolnych symboli Daedalusa.

    {"command":"mover_inspect","name":"MOVER_VOB_NAME"}

mover_inspect tylko odczytuje stan obiektu zCMover, parametry ruchu, pozycję i do 64 klatek kluczowych. related_target jest wyłącznie informacją o skonfigurowanym celu. trigger_invoked zawsze jest false; ta komenda nie uruchamia movera. Podczas rejestrowania zdarzeń każde wywołanie emituje world.mover_observed z tym samym snapshotem; nie jest to ciągłe monitorowanie.

### Sterowanie bohaterem — opt-in

Ruch jest realizowany przez hook oCAIHuman::DoAI, a nie przez bezpośrednie przesuwanie pozycji ani własną symulację fizyki. Hook wstrzykuje wejście wyłącznie dla AI aktualnego, żywego bohatera w tym samym świecie. Tuż przed oryginalnym DoAI ustawia wybrany klawisz, zwiększa control_ai_frames, wywołuje oryginalne AI dokładnie raz, a następnie przywraca stan klawisza z tej klatki. Przy rozpoczęciu operacji zapisywany jest wcześniejszy stan wejścia; przy jej zakończeniu plugin go odtwarza, usuwa aktywną operację i zwraca input_released:true.

Po zwolnieniu wejścia operacje ruchu próbkują pozycję asynchronicznie przez maksymalnie 1200 ms. `position_settled` oznacza, że pozycja pozostawała w promieniu 3 jednostek przez co najmniej 200 ms; `settlement_ms` podaje czas tej fazy. `player_walk_to` zwraca `target_reached` wyłącznie po stabilizacji wewnątrz żądanej tolerancji. Jeśli bohater stabilnie minie cel, odpowiedź ma `target_overshot`; jeśli po 1200 ms nie uzyska stabilnej pozycji wewnątrz tolerancji, ma `movement_unsettled`. Anulowanie i termin żądania są kontrolowane również podczas stabilizacji. Zmiana świata lub utrata bohatera przerywa każdą operację; `player_walk_to` dodatkowo przerwie ją po utracie HP albo pojawieniu się wrogiego celu. Po zwolnieniu wejścia żadna z tych ścieżek nie wstrzykuje go ponownie. Ruch do celu stosuje dodatkowe wejście `GAME_SLOW`, raportowane przez `movement_modifier`; dla pozostałych ruchów pole jest `null`. `elapsed_ms` obejmuje także oczekiwanie na stabilizację.

control_ai_frames potwierdza jedynie dotarcie wejścia do hooka. distance_moved to rzeczywista odległość euklidesowa 3D w surowych jednostkach świata Gothic. player_walk_to raz ustawia znormalizowany poziomy kierunek przez SetHeadingAtWorld, po czym emuluje wejście do przodu zwykłym przetwarzaniem AI. Nie używa pathfindingu, nie omija przeszkód i nie symuluje fizyki ani animacji.

Na punktach kontrolnych hooka renderującego najpierw sprawdzane jest anulowanie, a potem termin całego żądania; gdy oba warunki są widoczne jednocześnie, pierwszeństwo ma cancelled. Upływ duration_ms komendy player_move zwraca duration_elapsed nawet przy zerowym dystansie. player_walk_to zwraca target_reached po wejściu w tolerancję, movement_stalled przy braku postępu lub movement_timeout po upływie czasu przed dojściem. Upływ terminu żądania podczas sterowania również kończy operację jako movement_timeout. Anulowanie, wygaśnięcie, zmiana świata, utrata bohatera i błędy kończą operację przez przywrócenie wejścia i wyczyszczenie aktywnego sterowania.

Komendy player_teleport, player_turn, player_move i player_walk_to są domyślnie wyłączone. Wymagają allow_player_control:true w lokalnym pliku konfiguracji i potwierdzenia capabilities.mutating.player_control:true przez ping. Flaga player_control w capabilities.mutating jest zbiorczą informacją o dostępie, a nie nazwą komendy.

    {"command":"player_teleport","waypoint":"WP_TARGET","look_at":[0,0,0]}

player_teleport wymaga position albo waypoint; można dodać look_at. Zwraca pozycję przed, żądaną i rzeczywistą. Ustawienie pozycji używa SetPositionWorld; silnik ponownie sprawdza kolizję w następnym kroku ruchu. Teleport nie jest testem chodzenia.

    {"command":"player_turn","look_at":[100,0,200]}

player_turn zmienia poziomy kierunek bohatera. look_at musi różnić się poziomo od jego aktualnej pozycji.

    {"command":"player_move","direction":"forward","duration_ms":1000}

player_move przyjmuje direction: forward, backward, strafe_left albo strafe_right oraz duration_ms 100–30000 (domyślnie 1000). Wstrzykuje wejście gracza tuż przed przetworzeniem jego AI i po zakończeniu przywraca poprzedni stan klawisza. Odpowiedź podaje pozycję początkową i końcową, distance_moved, elapsed_ms, input_released, world_matched oraz control_ai_frames — liczbę klatek AI, w których plugin podał wejście. W scenie sterowanej skryptem lub przy blokadzie ruchu żądanie może zakończyć się bez przemieszczenia; sprawdzaj distance_moved zamiast zakładać ruch na podstawie reason.



#### Stan ciała i ruchy modyfikowane (v0.5.0, eksperymentalne)

`player_state` zwraca dodatkowe pole `body_state` (`raw_id`, `base_id`, `name`, `category`, `interruptable`, `free_hands`, `modifiers`) opisujące bieżący stan ciała bohatera na podstawie `oCNpc::GetBodyState` i stałych `BS_*`. Pole jest tylko do odczytu i nie zmienia dotychczasowych pól odpowiedzi.

`player_move` przyjmuje dodatkowo `direction:"jump_forward"` (wejście `GAME_UP` z modyfikatorem `GAME_SMOVE`) oraz `direction:"sneak_forward"` (`GAME_UP` z `GAME_SNEAK`). Oba wymagają `allow_player_control:true`, są eksperymentalne, a przypisanie klawiszy do skoku i skradania się jest założeniem do potwierdzenia w Gothic II. Odpowiedź zawiera `movement_modifier`, `experimental:true`, `expected_body_state`, `modifier_effect_observed`, `body_state_before`, `body_state_after` i `body_states_observed`. Operacja kończy się sukcesem tylko wtedy, gdy oczekiwany stan ciała (`jump` albo `sneak`) został zaobserwowany; w przeciwnym razie `reason` to `expected_body_state_not_observed`.

```json
{"command":"player_move","direction":"sneak_forward","duration_ms":1500}
```

`player_state` zwraca także tylko do odczytu obiekt `progression` (v0.5.0, eksperymentalny): `level`, `experience_points`, `experience_points_next_level`, `learn_points`, `attributes` (siła, zręczność, HP), `talents` (`id`, `name`, `skill`, `value` z `GetTalentSkill` i `GetTalentValue`), `magic` (mana, aktywny czar i jego kategoria, poziom, scroll, wybrany czar księgi) oraz `ranged` (wyposażona broń dystansowa i dostępność amunicji z `IsMunitionAvailable`). Są to odczyty pól silnika; nie dowodzą, że czar lub strzał można wykonać.

We wcześniejszym buildzie A6107754 odpowiedzi sterowania zawierają także `direction`, `movement_method`, `orientation_restored` i `input_state_frames`. To ostatnie pole zlicza klatki AI, w których odczyt stanu ustawionego wejścia był dodatni; nadal nie dowodzi samo w sobie ruchu. `movement_method` przyjmuje `engine_direction_input` dla ruchu do przodu/tyłu, `lateral_heading_forward` dla strafe i `forward_to_target` dla `player_walk_to`. `orientation_restored` potwierdza przywrócenie tymczasowo zmienionego kierunku; jest też prawdziwe, gdy polecenie nie zmieniało kierunku.

W izolowanym testbedzie v0.2.0 (Gothic II 2.6 (fix), Union 1.0M, `useGothic1Controls=1`) test `strafe_left` przez 1 014 ms / 87 klatek AI dał 0,092 jednostki, a `strafe_right` przez 1 014 ms / 83 klatki dał 0,108 jednostki; w obu przypadkach współrzędne X/Z pozostały bez zmian, a wejście zostało zwolnione. Próby wykonano na otwartym, podpartym fragmencie `NW_NATURE_PATH_05`. W tym historycznym buildzie kod mapował żądania na `GAME_STRAFELEFT` (18) i `GAME_STRAFERIGHT` (19), a testbed zawierał wpisy `keyStrafeLeft=d3001e00` i `keyStrafeRight=d1002000`.

Na wcześniejszym buildzie A6107754 (SHA-256 `A6107754FFF3DDBDCC3066311D4735406874CF3805308E40E6DCDF6262BC9D1F`) `player_move` realizuje strafe przez tymczasowe ustawienie kierunku prostopadłego do początkowego i wejście `GAME_UP`; po zakończeniu przywraca poprzedni kierunek. W odrębnych, świeżo wczytanych przebiegach slotu testowego 10, z dobytą bronią, `strafe_left` przesunęło bohatera z `[30702.890625,4540.33984375,-19601.953125]` do `[30646.787109375,4546.50830078125,-19840.306640625]`: 244,945 jednostki całkowitego ruchu i −244,855 jednostki signed lateral displacement. `strafe_right` przesunęło go z `[30702.640625,4539.25048828125,-19603.56640625]` do `[30655.12890625,4546.99755859375,-19839.59375]`: 240,886 jednostki całkowitego ruchu i +240,755 jednostki signed lateral displacement. Oba wyniki miały prawidłowy znak kierunku, `input_state_frames` 59/76, `control_ai_frames` 59/76, `orientation_restored:true`, `input_released:true`, `world_matched:true` i HP 40→40. Na wydaniu 897E0102 fallback ponownie potwierdzono: 129,107 jednostki w lewo i 127,883 w prawo, z prawidłowym znakiem rzutu bocznego, zwolnionym wejściem i przywróconą orientacją. Natywne wejście `GAME_STRAFELEFT/RIGHT` pozostaje niepotwierdzone. Raportuj pozycje i `distance_moved`, ponieważ liczba klatek ani `reason=duration_elapsed` nie dowodzą ruchu.

Dla porównania, w tym samym profilu i punkcie użytkownik ręcznie przytrzymał zwykłe klawisze Strafe Left i Strafe Right. Po krótkim przytrzymaniu pozycja zmieniła się odpowiednio z `[31345.0,4566.6099,-19282.0]` na `[31695.9531,4579.3496,-19281.4141]` (X +350,9531) oraz z `[31345.0,4566.5381,-19282.0]` na `[30685.5508,4563.0791,-19280.9531]` (X −659,4492). Zatem świat i zwykłe wejście Gothica dopuszczały ruch boczny. Historyczne niepowodzenie wynikało ze ścieżki wejściowej pluginu; kandydat A6107754 stosuje opisaną wyżej metodę zastępczą. Traktuj strafe jako potwierdzone dla tej metody na A6107754, a nie jako test silnikowego wejścia bocznego. `player_walk_to` także obraca postać i idzie do przodu, lecz nie mierzy ruchu bocznego.

Wcześniejsza odpowiedź `player_move forward` zakończyła się w `[31554.6699,4557.1162,-19128.9570]`; późniejszy, osobny odczyt `player_state` zwrócił `[31538.0820,4564.9063,-19201.3184]`, czyli pozycję oddaloną o około 74,646 jednostki. Oba miejsca kodu korzystają z tej samej pozycji świata VOba, a odległość jest standardową normą euklidesową. Różnica jest niemal równoległa do poprzedniego kierunku ruchu (cosinus 0,99999) i odpowiada około 0,30 s wcześniejszej prędkości chodu. Jest zgodna z późniejszym odczytem świata po upływie czasu; ponieważ dokładnego odstępu i stanu wejścia nie zarejestrowano, nie można ustalić konkretnej przyczyny. Nie ma dowodu na błąd źródła pozycji lub obliczenia odległości.

    {"command":"player_walk_to","waypoint":"WP_TARGET","duration_ms":5000,"tolerance":100,"stagnation_ms":2500}

player_walk_to wymaga target jako wektora współrzędnych albo waypoint jako nazwy punktu. Przyjmuje duration_ms 100–30000 (domyślnie 5000), tolerance 20–1000 (domyślnie 100) i stagnation_ms 500–10000 (domyślnie 2500). Ustawia kierunek i podaje wejście do przodu razem z `GAME_SLOW` podczas przetwarzania AI. Nie wyznacza ścieżki omijającej przeszkody. Zwraca pozycje, dystans, target_distance, target_reached, reason, movement_modifier, position_settled, settlement_ms, input_released i control_ai_frames. Zatrzymanie postępu kończy operację kodem movement_stalled. Przy przekroczeniu terminu, anulowaniu, zmianie świata albo utracie bohatera plugin zwalnia wejście.

### Screenshot i monitorowanie

screenshot nie wymaga dodatkowych pól. Po renderowaniu bieżącej klatki zapisuje plik TGA 32-bit w katalogu wymiany, pod generowaną, bezpieczną nazwą devbridge-<id>.tga. Nie nadpisuje istniejącego pliku. Odpowiedź zwraca filename, path, format, bytes i capture_stage. Plugin dostarcza obraz; jego interpretacja należy do klienta.

    {"command":"monitor","target_type":"player","duration_ms":5000,"interval_ms":250,"max_samples":20,"stagnation_ms":1000,"reference_vob":"NPC_VOB_NAME"}

target_type to player, npc albo mover; npc i mover wymagają target z nazwą VOba. Opcjonalny reference_vob dodaje reference_distance. duration_ms ma zakres 100–30000, interval_ms 50–5000, max_samples 1–256, a stagnation_ms 0–10000. Monitor zwraca próbki pozycji i zależnie od celu dane NPC, ruchu albo klatek movera. Kończy się po upływie czasu, limicie próbek albo wykryciu braku postępu. Żądanie nadal podlega deadline i plikowi cancel.<id>; po timeout/cancel operacja zwraca błąd i usuwa aktywne żądanie. Jednocześnie może działać tylko jedna operacja monitorowania lub sterowania bohaterem.

Dodatkowy `target_type:"daedalus"` (v0.6.0, tylko odczyt) próbkuje do 8 globalnych zmiennych skryptowych (`int`, `float`, `string`; element 0) podanych w `symbols`. Każda próbka zawiera `values` i listę `changed` względem poprzedniej próbki. `stop_on_change:true` kończy monitor z `reason:"value_changed"` przy pierwszej zmianie, a `stagnation_ms` kończy go z `no_progress`, gdy żadna wartość nie zmieniała się przez podany czas. Zmienne instancyjne (`classvar`) i symbole nieskalarne są odrzucane. Wartości tekstowe są ograniczone do 512 znaków.

```json
{"command":"monitor","target_type":"daedalus","symbols":["KAPITEL","MIS_FindOrc"],"duration_ms":10000,"interval_ms":250,"stop_on_change":true}
```

### Dodatkowe kody błędów

| Kod błędu | Znaczenie |
| --- | --- |
| vob_search_unavailable | Metadane klasy VOb nie są dostępne. |
| vob_not_found | Nie znaleziono wskazanego VOba lub punktu odniesienia. |
| vob_hierarchy_unavailable | Węzeł VOba w drzewie świata jest niedostępny albo uległ zmianie. |
| npc_search_unavailable | Metadane klasy NPC nie są dostępne. |
| npc_not_found | Nie znaleziono NPC. |
| object_not_npc | Wskazany VOb nie jest NPC. |
| player_unavailable | Bohater jest niedostępny, martwy albo nieświadomy. |
| waynet_unavailable | WayNet bieżącego świata nie jest dostępny. |
| waypoint_not_found | Nie znaleziono waypointa. |
| object_not_mover | Wskazany VOb nie jest zCMover. |
| event_manager_unavailable | Silnik nie udostępnia kolejki zdarzeń wymaganej przez interakcję. |
| input_unavailable | System wejścia gry nie jest dostępny dla sterowania bohaterem. |
| operation_busy | Inna operacja monitorowania lub sterowania jest aktywna. |
| target_not_found | Zniknął monitorowany cel. |
| reference_not_found | Zniknął obiekt odniesienia monitora. |
| player_changed | Aktywny obiekt bohatera zmienił się podczas monitorowania. |
| movement_stalled | Pozycja bohatera nie zrobiła wymaganego postępu; wejście zostało zwolnione. |
| movement_timeout | Próba dojścia nie dotarła do celu w wyznaczonym czasie. |
| movement_failed | Nieoczekiwany błąd operacji ruchu; wejście zostało zwolnione. |
| monitor_failed | Nieoczekiwany błąd monitorowania. |
| renderer_unavailable | Renderer nie jest dostępny podczas screenshotu. |
| screenshot_directory_unavailable | Nie można utworzyć katalogu wyjściowego screenshotu. |
| screenshot_exists | Wygenerowana ścieżka screenshotu już istnieje; plik nie jest nadpisywany. |
| screenshot_capture_failed | Nie udało się skopiować albo przygotować bufora klatki. |
| screenshot_save_failed | Nie udało się zapisać poprawnego, niepustego pliku TGA. |
| screenshot_failed | Nieoczekiwany błąd screenshotu. |
## Komendy dodane w v0.3.0

Ta sekcja opisuje 26 komend dodanych w publicznym wydaniu [v0.3.0 (Pre-release)](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0). Wydanie zachowuje 31 komend z v0.2.0 i protokół 1, łącznie 57 komend.

### Stan gry i menu

`game_state` działa bez aktywnego świata, jeśli hook menu lub renderera jest dostępny. Zwraca `world_ready`, `world_name`, stany gry, menu, dialogu, sceny, ekwipunku, zapisu/odczytu, zmiany świata, śmierci i blokady wejścia. Każdy stan ma oznaczenie `confirmed`, `likely`, `unknown` lub `unavailable`; pola `control_blockers` wyjaśniają, dlaczego zwykłe sterowanie może być niedostępne. Brak aktywnego dialogu sam w sobie nie potwierdza dostępności sterowania.

`menu_state` opisuje aktywne menu i zaznaczoną pozycję. `menu_list` zwraca stronę pozycji z wewnętrznymi identyfikatorami, widocznym tekstem, typem i akcją, dostępnością, widocznością i stanem zaznaczenia. `offset` ma zakres 0–150, a `limit` 1–100. Identyfikatory silnika nie zależą od języka interfejsu; tekst wyświetlany może być niemiecki lub polski.

Wymagana jest konfiguracja `allow_menu_control:true`. Najpierw odczytaj listę, następnie wybierz element przez `menu_select`, a do aktywacji użyj `menu_open` z `confirm_item_id` równym stabilnemu ID zaznaczonej pozycji. Działania rozpoznane po ID jako nowa gra, wyjście, usunięcie lub zapis wymagają dodatkowo `confirm_destructive:true`; pozycja wczytywania nie jest traktowana jak zapis/nadpisanie. `menu_back` wysyła Escape przez obsługę silnika tylko wtedy, gdy aktywne jest menu; bez menu zwraca `menu_unavailable` i nie otwiera pauzy z poziomu rozgrywki. Odpowiedź aktywacji potwierdza przyjęcie przez silnik, a nie końcowy rezultat; stan menu odczytaj ponownie.

    {"command":"menu_select","menu_id":"<menu_id>","item_id":"<item_id>"}
    {"command":"menu_open","confirm_item_id":"<selected_item_id>"}
    {"command":"menu_open","confirm_item_id":"<destructive_item_id>","confirm_destructive":true}

### Zapisy gry

`save_list` zwraca strony slotów aktywnego moda (`offset` 0–100, `limit` 1–100), a `save_inspect` odczytuje metadane jednego slotu (slot 0–99). Dostępność zależy od inicjalizacji menedżera zapisów silnika; plugin nie zakłada wspólnej ścieżki `saves` dla różnych profili.

Wymagana jest konfiguracja `allow_save_operations:true`. `save_create` używa mechanizmu zapisu silnika i zapisuje wyłącznie w slocie menedżera bieżącego moda. Zajęty slot wymaga jednocześnie `overwrite:true` i `confirm_overwrite_slot` równemu jego numerowi. `save_load` wymaga `confirm_load_slot` równego `slot`, otwartego menu wczytywania zapisów silnika oraz istniejącego, zgodnego zapisu. Wskazany slot musi mieć widoczny i wybieralny wiersz; plugin wybiera go i aktywuje standardową obsługą menu silnika. Gdy menu wczytywania nie jest aktywne, najpierw otwórz je przez `menu_select` i `menu_open`. Odpowiedzi `save_create` i `save_load` zawierają główne pole `ok`: ma ono wartość `true` dla statusów `running`, `loading` i `completed`, a `false` dla statusów `failed` i `unconfirmed`. Anulowanie żądania nie przerywa trwającego zapisu na dysk. `operation_id` pozwala powtórnie odczytać wynik tej samej operacji; `save_status` udostępnia ostatni status. Stan `loading` ani samo zaobserwowanie przejścia silnika nie są sukcesem: wynik jest potwierdzany dopiero, gdy ładowanie zakończy się aktywnym światem i zmianą kontekstu świata lub bohatera. Brak takiej zmiany po 120 sekundach zwraca `unconfirmed`; odpowiedź zawiera też `transition_observed`.

    {"command":"save_list","offset":0,"limit":100}
    {"command":"save_inspect","slot":1}
    {"command":"save_create","slot":2,"name":"DevBridge regression"}
    {"command":"save_create","slot":2,"overwrite":true,"confirm_overwrite_slot":2,"name":"DevBridge regression"}
    {"command":"save_load","slot":1,"confirm_load_slot":1,"operation_id":"load-test-001"}
    {"command":"save_status"}

### Dialogi i interakcje ze światem

`dialogue_state` łączy stan menedżera rozmów z widokami dialogu silnika. Gdy `oCInformationManager::Info` nie udostępnia listy, `dialogue_choices` odczytuje bieżące pozycje z widoku `DlgChoice`; `dialogue_select` wymaga aktualnego `choice_id`, opcjonalnie także bieżącego `topic`, i odrzuca nieaktualne lub niedostępne pozycje jako `stale_dialogue_choice`. `dialogue_advance` działa tylko wtedy, gdy silnik nie oczekuje wyboru. Zleca jedną klatkę standardowego wejścia `GAME_ACTION` przez `oCAIHuman::DoAI` i od razu zwraca `status:"submitted"`, `operation_id` oraz `result_confirmed:false`. Zdarzenie `dialogue.advance_input_dispatched` potwierdza, że wejście przeszło przez klatkę AI i zostało zwolnione; samo w sobie nie dowodzi, że silnik przesunął dialog. `dialogue.advance_confirmed` potwierdza zmianę tekstu, tematu, stanu oczekiwania albo zakończenie sesji po tej klatce; `dialogue.advance_unconfirmed` opisuje brak wejścia, zmianę sesji/tematu/stanu przed wejściem, zmianę świata/gracza lub brak postępu silnika. Przed wysłaniem klatki kod ponownie sprawdza sesję, temat i stany oczekiwania oraz zapisuje aktualny tekst, a po niej przywraca poprzedni stan wejścia. Odpowiedź zachowuje pole `engine_handled` dla zgodności; przy tej asynchronicznej ścieżce ma ono wartość `false` i nie oznacza wyniku operacji. `dialogue_history` filtruje bufor do zdarzeń `dialogue.*`; tekst jest odczytywany z widoku rozmowy Gothica, porządkowany według położenia wierszy i dołączany do sesji z identyfikatorem `dialogue_id`. Nazwa mówiącego jest podawana tylko wtedy, gdy pierwszy wiersz odpowiada nazwie NPC znanej silnikowi; w przeciwnym razie pozostaje niedostępna. Wybrana odpowiedź gracza nie jest ponownie raportowana jako wypowiedź NPC.

`player_state` i `npc_inspect` rozróżniają aktywny dialog od samego powiązania `talkOther`. Pole `dialogue.active` jest potwierdzone, gdy postać uczestniczy w aktywnym menedżerze albo gdy widok rozmowy jest widoczny i istnieje powiązanie uczestników. `participant_link_active` zachowuje surową informację o takim powiązaniu.

`npc_interact` sprawdza zwykłe warunki dostępności NPC, ustawia go jako cel i przez hook `oCAIHuman::DoAI` podaje na jedną klatkę standardowe wejście `GAME_ACTION`. Nie wywołuje funkcji Daedalusa ani nie omija warunków fabularnych i stanu AI NPC. Odpowiedź `status:"submitted"` oznacza jedynie wysłanie wejścia; potwierdzenie pojawia się osobno dopiero po wykryciu aktywnej rozmowy z tym NPC. Wejście zostaje przywrócone po klatce AI. Polecenie wymaga jednocześnie `allow_dialogue_control:true` i `allow_world_interactions:true`.

`vob_focus`, `vob_interact` i `item_pickup` wymagają `vob_id` zwróconego przez bieżącą diagnostykę. Uchwyt jest ograniczony do świata i unieważniany po jego zmianie; nazwa VOba nie jest używana jako jedyny identyfikator. `vob_interact` wymaga obiektu pochodnego od `oCMobInter`, odległości do 300 jednostek oraz zgody `CanInteractWith` silnika. Następnie ustawia cel i przez hook `oCAIHuman::DoAI` podaje standardowe wejście `GAME_ACTION` przez jedną klatkę AI, po czym przywraca poprzedni stan wejścia. Nie wysyła bezpośrednio `EV_USEMOB`, nie wywołuje funkcji skryptowych i nie wymusza stanu obiektu. Odmowa `CanInteractWith` zwraca `interaction_unavailable` przed wysłaniem wejścia. Odpowiedź `status:"submitted"` oznacza tylko próbę; późniejsze `world.vob_interaction_confirmed` albo `world.vob_interaction_unconfirmed` opisuje wynik obserwowany w silniku. Potwierdzenie może wynikać ze zmiany stanu obiektu, powiązania gracza z obiektem albo stanu ciała gracza. Brak potwierdzenia po 3 sekundach oznacza, że silnik nie rozpoczął wykrywalnej interakcji. `item_pickup` także korzysta ze zwykłej ścieżki silnika, a efekt należy potwierdzić przez `inventory_list`.

Na lokalnym kandydacie x86 Release `94670B13` (SHA-256 `94670B13884712DE48718CE633231F6394C34FE316996F32F3FAF17692645C49`) sekwencja slotu testowego 10 potwierdziła cykl: `item_drop` zmniejszył odczytaną liczbę sztyletów 1→0, `vob_search` znalazł upuszczony `oCItem` `ITMW_1H_VLK_DAGGER` 107,272 jednostki od gracza, a `item_pickup` i odczyt końcowy przywróciły liczbę 0→1. Sekwencja PASS 5/5; nie zapisano gry. Wyszukiwanie zwróciło właściwy przedmiot, lecz zakończyło się limitem czasu po 17 728 węzłach (`scan_time_limited:true`, `scan_truncated:true`), więc nie potwierdza pełnego skanu świata. Kandydat jest lokalny i nieopublikowany.

W testach wydania v0.3.0 rzeczywistą interakcję z łóżkiem potwierdzono przez zmianę stanu ciała gracza i powiązanie z obiektem, mimo że liczbowy stan łóżka pozostał bez zmian. Widok wyboru pory snu został udostępniony przez API dialogów jako widok związany z `PC_HERO`; obecna diagnostyka nie odróżnia jeszcze takiego menu obiektu od rozmowy z NPC.

`inventory_list` zwraca stronicowany odczyt przedmiotów (`offset` 0–100000, `limit` 1–100). `inventory_use` wskazuje `instance_id`, a opcjonalnie `name_id`, by ograniczyć ryzyko użycia niewłaściwego przedmiotu. Wymaga `allow_world_interactions:true`; wynik silnika jest raportowany jako przyjęty lub odrzucony, ale efekt należy potwierdzić ponownym odczytem. `journal_read` stronicuje rzeczywiście zapisane wpisy (`offset` 0–100000, `limit` 1–64; do 512 tematów i 128 pozycji na temat) i obsługuje `section:"all"`, `"missions"` lub `"notes"`.

    {"command":"dialogue_choices"}
    {"command":"dialogue_select","choice_id":"<choice_id>","topic":"<topic>"}
    {"command":"npc_interact","vob_id":"<vob_id>"}
    {"command":"item_pickup","vob_id":"<vob_id>"}
    {"command":"inventory_list","offset":0,"limit":100}
    {"command":"inventory_use","instance_id":1001,"name_id":"ITFO_POTION"}
    {"command":"journal_read","section":"missions","offset":0,"limit":25}

### Zdarzenia runtime

`events_start` rozpoczyna rejestrowanie w pamięci, `events_read` zwraca do 128 zdarzeń po nieujemnym `after_id` (opcjonalnie z dokładnym filtrem `type` do 64 znaków), a `events_stop` kończy rejestrowanie. Bufor przechowuje najwyżej 256 wpisów; odpowiedź zawiera zakres ID i `overflow`, jeśli starsze wpisy wypadły. Zdarzenie zawiera `event_id`, `time_unix_ms`, `type`, dostępny kontekst świata oraz szczegóły. Obecna implementacja rejestruje obserwowane zmiany świata, gracza, zdrowia i śmierci gracza, pauzy, menu, dialogu, operacji zapisu/odczytu, a także wysłane przez API próby interakcji. Dla interakcji VObów wynik jest rejestrowany jako `world.vob_interaction_confirmed` albo `world.vob_interaction_unconfirmed`; samo zdarzenie `submitted` nie potwierdza działania silnika. Wpisy `world.npc_observed`, `world.mob_observed`, `world.mover_observed` i `world.trigger_observed` są emitowane jako `result_observation` po udanym wywołaniu odpowiedniej komendy inspekcji podczas rejestrowania. Zawierają odczytany snapshot, a nie ciągły strumień zmian. Kolejne próbki `npc_inspect` tego samego NPC mogą dodatkowo wyemitować `world.npc_state_transition`, gdy zmieni się obserwowany podpis stanu życia, akcji, podstanu, rutyny, fazy, pozycji celu AI, tożsamości celu NPC/przedmiotu, waypointu, wroga/fokusu lub aktywnej percepcji. To porównanie jawnych odczytów, więc krótkie stany pomiędzy nimi mogą zostać pominięte. Nie są automatycznie wykrywane wszystkie aktywacje triggerów i moverów, śmierć i obrażenia wszystkich NPC ani wpisy dziennika. Rejestracja nie zapisuje danych na dysk.

### Uprawnienia i kody błędów v0.3.0

Uprawnienia dodane w v0.3.0 są domyślnie wyłączone: `allow_menu_control`, `allow_save_operations`, `allow_dialogue_control` i `allow_world_interactions`. Są odrębne od uprawnień v0.2.0. Konfiguracja jest buforowana po uruchomieniu gry; po jej zmianie uruchom grę ponownie.

| Kod błędu | Znaczenie |
| --- | --- |
| game_state_blocked | Operacja nie jest dozwolona w bieżącym stanie świata, menu, pauzy, dialogu, sceny lub blokady sterowania. |
| menu_unavailable | Brak aktywnego menu. |
| menu_item_not_found / ambiguous_menu_item | ID pozycji nie istnieje w aktywnym menu albo nie jest unikalne. |
| stale_menu | Menu zmieniło się od czasu odczytu. |
| menu_item_unavailable / menu_selection_failed | Pozycja jest ukryta, wyłączona lub silnik nie przyjął zaznaczenia. |
| menu_action_confirmation_required / destructive_confirmation_required | Brakuje jawnego potwierdzenia wskazanego elementu lub działania potencjalnie destrukcyjnego. |
| save_manager_unavailable / save_slot_unavailable | Menedżer albo slot nie jest dostępny w aktywnym profilu. |
| save_not_found / save_incompatible | Zapis nie istnieje w bieżącym profilu albo silnik oznaczył go jako niezgodny. |
| overwrite_confirmation_required / load_confirmation_required | Brakuje potwierdzenia wskazującego dokładnie slot, który ma zostać zmieniony lub wczytany. |
| operation_in_progress | Trwa już obserwowana operacja wczytywania. |
| dialogue_not_active / dialogue_not_waiting_for_choice / dialogue_choice_required / dialogue_view_unavailable | Menedżer dialogu nie jest w stanie wymaganym do odczytu, wyboru lub przejścia dalej. |
| stale_dialogue_choice | Wybór pochodzi z poprzedniego tematu lub sesji dialogowej. |
| stale_vob_id / invalid_target | Uchwyt jest nieaktualny albo wskazuje niewłaściwą klasę celu. |
| target_too_far / interaction_unavailable | Silnik lub ograniczenia normalnej interakcji nie pozwalają wykonać działania. |
| inventory_item_not_found | Wskazany przedmiot nie znajduje się już w ekwipunku. |
| world_changed | Świat zmienił się w trakcie żądania. |

### Porównanie stanu przed i po wczytaniu

`tests/New-DevBridgeStateSnapshot.ps1` zapisuje snapshot API do JSON; można podać nazwy NPC, VObów, moverów i symboli Daedalusa do porównania. `tests/Compare-DevBridgeSnapshots.ps1` porównuje snapshoty, obsługuje `ignore_paths`, `numeric_tolerance`, tolerancje per ścieżka oraz `expected_values`. Raport oddziela dopasowania, różnice i dane niedostępne. Skrypty wymagają PowerShell 7 i nie zapisują danych gry w repozytorium.

    pwsh -NoProfile -File .\tests\New-DevBridgeStateSnapshot.ps1 -GameRoot 'C:\Games\Gothic II' -NpcNames NPC_VOB_NAME -MoverNames MOVER_VOB_NAME -DaedalusSymbols GLOBAL_SYMBOL -OutputPath .\before.json
    pwsh -NoProfile -File .\tests\Compare-DevBridgeSnapshots.ps1 -BeforePath .\before.json -AfterPath .\after.json -RulesPath .\comparison-rules.json -ReportPath .\comparison-report.json

Przykładowy plik reguł pozwala pominąć czas wykonania, ustawić tolerancje pozycji i wskazać oczekiwany świat oraz zdrowie bohatera:

    {
      "ignore_paths": ["captured_at_utc", "player.ai.action_elapsed"],
      "tolerances": {"player.position.x": 25, "player.position.z": 25},
      "expected_values": {"world.name": "NEWWORLD.ZEN", "player.health.current": 100}
    }

## Komendy dodane w v0.4.0

Wydana DLL x86 Release `897E0102` ma SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`. Zachowuje 57 komend v0.3.0 i dodaje 22 poniższe, łącznie 79 nazw; protokół pozostaje w wersji 1. Macierz testbedu odnotowuje runtime dla 51 komend. Routing mock 79/79 jest oddzielnym dowodem automatycznym i nie oznacza pełnego runtime wszystkich poleceń. Szczegóły oraz ograniczenia przypisane do buildów znajdują się w [raporcie testbedu](TESTBED-STATUS.md).

### Walka i obrażenia
Historyczny lokalny kandydat x86 Release `94670B13` (SHA-256 `94670B13884712DE48718CE633231F6394C34FE316996F32F3FAF17692645C49`) skompilował się; mock protokołu zaliczył 8/8 grup i routing 79 komend, a walidacja runnera sekwencji 13/13. W dodatkowym, skróconym czasowo runtime w slocie 10 bohater miał 40/40 HP, gdy akcja się rozpoczęła. Goblin w ruchu 12 został wykryty w odległości 70,258; wejście przetworzono przez 3 klatki AI, postać przemieściła się o 10,501 jednostki, po czym 32 ms od `input_processed_at` Goblin zadał 5 HP (40→35, ruch 13). Wejście zwolniono, ale unik nie został potwierdzony. Wcześniejsza próba tego SHA wykonała 32 klatki i przemieściła postać o 126,301 jednostki, lecz przed wysłaniem żądania bohater miał już 35/40 HP. Oba wyniki potwierdzają przetworzenie sterowania/ruch; nie dowodzą uniknięcia konkretnego ciosu. Kandydat pozostaje lokalny i nieopublikowany.

W runtime przeprowadzonym na buildzie x86 Release `7E2C5324` (SHA-256 `7E2C5324274F7C60C6A7CE814CAA9CB78724BC591F13DAD88AD8ECDA33422981`) kontroler ukończył runtime w Gothicu po pokonaniu Goblina: 4 potwierdzone trafienia po 5 HP w 5 próbach, 20→0 HP; jedno wejście nie trafiło. Bohater zachował 40/40 HP. Kontroler wykonał 1 próbę bloku i 3 wiadomości `EV_PARADE`, odnotował jedną obserwację obrony, zakończył się `target_dead` po 11,063 ms, ustawił `input_released:true`, a kolejny `ping` zadziałał. `combat.block_observed` podało `guard_release_reason:"target_attack_recovered"`. Test potwierdza samodzielne pokonanie tego przeciwnika, ale nie skuteczną obronę: `combat.parry_effect` nie wystąpiło i nie było obrażeń gracza do sklasyfikowania jako zablokowane. Testbed przywrócono do bazowych DLL/config, 60 zapisów pozostało bez zmian, procesów testbedu nie było.

Na poprzednim buildzie x86 Release B2EB22D5 (SHA-256 `B2EB22D537FEFA83FE23BFFB1EC5C65882AAD8DE5EA1F8C01B9BCCCF3ABBAD10`) runtime na własnym slocie 10 zadał Goblinowi 5 HP (20→15) jednym trafieniem. Kontroler wykonał 1 próbę ataku i 2 próby bloku, wysłał 15 wiadomości `EV_PARADE`, odnotował 2 obserwacje obrony, 632 klatki ataku przy obronie (372 w zasięgu) i zakończył się z `max_attack_attempts`, `input_released:true`; HP gracza w wyniku kontrolera wynosiło 40/40. Późniejszy cios Goblina (40→35 HP) rozstrzygnął się 573 ms po zakończeniu kontrolera przy `victim_defending_before_damage:false` i `victim_can_parade_attacker_before_damage:false`. Hook `combat.parry_effect` nie zarejestrował wywołania. Ten test potwierdza normalne trafienie gracza i działanie guarda/orientacji, ale nie potwierdza redukcji obrażeń ani udanego parowania.

Przed każdą wiadomością `oCMsgAttack::EV_PARADE` komenda `combat_block` i kontroler `combat_engage` obracają bohatera w stronę aktualnego celu. Zdarzenie `combat.block_message_submitted` kontrolera zapisuje przed wysłaniem `player_fight_move_before_message`, `player_can_parade_attacker_before_message` oraz `player_facing_dot_to_target_before_message`. Wartości te opisują warunki przekazane silnikowi, a nie potwierdzenie obrony.

Po przetworzeniu klatki pole combat_state.last_action dla combat_dodge zawiera pozycję bohatera przed i po klatce, player_position_delta, movement_observed, player_damage_since_submission oraz effect_observation_status. Obserwacja może pozostać pending do 250 ms, aby silnik zdążył zastosować ruch po klatce AI. effect_confirmed:true oznacza przemieszczenie większe niż 1 jednostka bez zdarzenia oCNpc::OnDamage gracza w tym oknie. Potwierdza to ruch, a nie uniknięcie konkretnego ataku; porównuj stan walki i kolejność zdarzeń obrażeń.

`combat_dodge` opcjonalnie przyjmuje `wait_for_attack:true`, `wait_for_attack_timeout_ms` (100–10000 ms, domyślnie 5000) oraz `direction` (`backward`, `strafe_left` lub `strafe_right`; domyślnie `backward`). W tym trybie plugin czeka w pętli gry na wrogi ruch ataku wskazanego NPC w zasięgu `max(GetFightRange(),100)+50`, a następnie tuż przed wejściem AI ponownie sprawdza ruch, wrogość i dystans. Podaje wybrany kierunek przez maksymalnie 32 klatki AI; pozostałe klatki są pomijane po pierwszym nowym zdarzeniu obrażeń gracza. Kierunek boczny łączy cofanie `GAME_DOWN` z natywnym wejściem `GAME_STRAFELEFT` lub `GAME_STRAFERIGHT`, nie zmieniając kierunku patrzenia. Jeśli gracz otrzyma obrażenia przed podaniem wejścia, wejście zostaje wstrzymane; jeśli okno ataku minie przed klatką AI, akcja czeka na kolejne okno aż do limitu. Początkowa odpowiedź ma `status:"waiting_for_target_attack"`; `combat_state.last_action` udostępnia identyfikator i status oczekiwania. Po limicie bez okna wynik podaje `input_not_processed` z powodem `attack_window_not_observed` albo `attack_window_missed_before_input`; obrażenia przed wejściem zwracają `player_damaged_before_attack_input`. Liczniki i ruchy okien odrzuconych przed wejściem są raportowane osobno. Parametr `direction` jest dostępny wyłącznie w trybie oczekiwania; bez `wait_for_attack` dotychczasowe natychmiastowe zachowanie pozostaje bez zmian. Nawet potwierdzone przemieszczenie w oknie obserwacji nie dowodzi uniknięcia konkretnego ciosu.
`combat_state` jest odczytem bez parametrów albo przyjmuje opcjonalny `target_vob_id` z bieżącego `npc_search`. `can_attack_estimate` bierze pod uwagę życie celu, odległość względem `GetFightRange` i blokady sterowania; nie uwzględnia wszystkich warunków animacji, wyposażenia i kolizji, więc nie potwierdza wykonalności ani trafienia. `equipped_weapon` opisuje broń wyposażoną lub rozpoznaną w dłoni, a `hands.right` i `hands.left` podają aktualne VOby trzymane w dłoniach wraz z uchwytem `vob_id`. `weapon_mode_raw` pochodzi z `oCNpc::GetWeaponMode`; `animation_weapon_mode_raw` to osobna wartość z kontrolera animacji. `weapon_drawn_estimate` opiera się na trybie NPC: wartość 3 oznacza broń dobytą, 0 lub 1 — niewyciągniętą, a tryb przejściowy lub nieznany daje `null`.

`damage_history` przyjmuje `after_event_id` (liczba nieujemna, domyślnie 0) i `limit` 1–128 (domyślnie 64). Zwraca maksymalnie 128 ostatnich wpisów hooka `oCNpc::OnDamage`, w tym HP przed/po, faktyczną utratę HP, dostępnego sprawcę, tryby obrażeń, broń i stany życia. `attacker_distance_at_resolution` podaje dystans zarejestrowany w hooku między poszkodowanym a rozpoznanym NPC sprawcą; dla braku takiego NPC wartość wynosi `null`. `hp_loss_confirmed` oznacza dodatnią zmianę HP odczytaną po obsłużeniu obrażeń przez silnik. Pola `victim_defending_before_damage`, `victim_fight_move_before_damage` i `victim_can_parade_attacker_before_damage` są przechwytywane przed wywołaniem obsługi obrażeń silnika; ostatnie pole pochodzi z `oCAniCtrl_Human::CanParade` dla sprawcy zgłoszonego przez silnik i przyjmuje `null`, jeśli sprawca lub kontroler animacji są niedostępni. To diagnostyka stanu wejściowego, a nie dowód zablokowania ciosu. `victim_defending_at_resolution` pozostaje odczytem stanu po obsłudze obrażeń.

`weapon_draw` i `weapon_sheath` nie wymagają pól payloadu. Wysyłają do event managera gracza standardową wiadomość silnika `oCMsgWeapon::EV_DRAWWEAPON` albo `oCMsgWeapon::EV_REMOVEWEAPON`; nie wymuszają zmiany slotów bezpośrednio. Dobycie wymaga broni w slocie wyposażenia, a schowanie może wskazać broń rozpoznaną w dłoni. Odpowiedź potwierdza wysłanie wiadomości (`message_submitted:true`), a nie zakończenie animacji ani skutek; sprawdź ponownie `player_state` lub `combat_state`, w tym `inventory.hands` i `weapon_drawn_estimate`. Brak broni zwraca `weapon_unavailable`, a nieprawidłowy stan `weapon_action_unavailable`.

Pojedyncze `combat_attack`, `combat_block` i `combat_dodge` przyjmują opcjonalny `target_vob_id`, ale wskazany NPC musi już być aktywnym wrogiem albo celem gracza. Atak wstrzykuje `GAME_ACTION` razem z `GAME_UP` na jedną klatkę AI; blok wysyła do event managera gracza wiadomość `oCMsgAttack::EV_PARADE`; `combat_dodge` wysyła jedną klatkę ruchu wstecz `GAME_DOWN` bez `GAME_ACTION`. Opcjonalny tryb `wait_for_attack` dla uniku opisano powyżej. Blok zwraca `status:"submitted"`, `message_submitted:true`, `input_released:true` i `result_requires_observation:true`; wysłanie wiadomości nie potwierdza obrony ani zablokowania ciosu. Dla ataku i uniku odpowiedź początkowa wymaga późniejszego odczytu `combat_state`, aby sprawdzić przetworzenie i zwolnienie wejścia. Samo przetworzenie uniku również nie dowodzi uniknięcia trafienia. Oceniaj efekt na podstawie pozycji przed i po, stanu walki, HP oraz kolejności zdarzeń w `damage_history`. Nie wymuszamy trafienia ani HP.

```json
{"command":"combat_attack","target_vob_id":"<current_npc_vob_id>"}
```

```json
{"command":"combat_dodge","target_vob_id":"<current_npc_vob_id>","wait_for_attack":true,"wait_for_attack_timeout_ms":5000,"direction":"strafe_left"}
```

`combat_engage` uruchamia ograniczony lokalny kontroler. Nie wymaga żądania klienta dla każdej klatki. Kontroler utrzymuje fokus na celu, próbuje podejść wejściem do przodu, może wysłać standardową wiadomość dobycia posiadanej broni, wykonuje ograniczone próby ataku i próbuje blokować, gdy diagnostyka celu pokazuje ruch ataku. Po zgłoszeniu ataku kontroler może otworzyć guard po ataku, jeżeli cel rozpocznie ruch ataku w zasięgu uruchomienia guarda przed następną akcją. W oknie guarda o maksymalnej długości 8 s kontroler ponawia `oCMsgAttack::EV_PARADE` co 80 ms tylko wtedy, gdy cel wykonuje ruch ataku, jest wrogi i znajduje się w zasięgu. Guard zwalnia 3 s po ostatnim wykrytym ruchu ataku albo po osiągnięciu limitu 8 s. Przy zgłoszeniu guarda i w każdej klatce AI kontroler ustawia poziomy kierunek bohatera ku celowi oraz `GAME_PARADE` przed kolejną klatką AI celu; utrzymuje klawisz między klatkami AI bohatera i przywraca poprzedni stan po zamknięciu okna lub zakończeniu kontrolera. Kontroler może wykonać najwyżej jedną automatyczną próbę bloku między kolejnymi próbami ataku. Po wykorzystaniu tej obrony, gdy cel nadal atakuje, status ustawia `action_state:"waiting_for_target_recovery"` i czeka na zakończenie jego ruchu przed kontrą. `block_message_submissions` zlicza wiadomości, a `block_input_submissions` i `block_input_state_frames` zliczają klatki, w których kontroler ustawił `GAME_PARADE` i odczytał jego stan jako aktywny; sam stan obrony, wejście ani nakładanie się animacji nie dowodzi zablokowania ciosu. Po osiągnięciu `max_attack_attempts` kontroler nie wysyła następnego ataku, lecz czeka do 4 s na rozstrzygnięcie ostatniej próby i okno guarda; warunek sukcesu, próg HP, timeout i utrata celu nadal mogą zakończyć działanie wcześniej. Gdy gracz wykonuje animację ataku, obrony lub odzyskiwania po trafieniu, kontroler ustawia `action_state:"waiting_for_player_recovery"` i czeka przed kolejną próbą. Nie wybiera ani nie tworzy broni, nie wykonuje pathfindingu i nie stosuje automatycznego uniku. Na DLL 43D4 kontroler pokonał `YGOBBO_GREEN` (20→0 HP) dwoma potwierdzonymi trafieniami w 10,573 s; gracz zakończył walkę z 40/40 HP i `input_released:true`. Osobny test `first_hit` potwierdził kontratak Goblina za 5 HP (40→35), po którym kontroler zakończył działanie i zwolnił wejście. Przeciwnik atakował dalej po zakończeniu operacji i później zabił gracza (40→0), więc nie był to test śmierci bohatera podczas aktywnego kontrolera. Na wcześniejszej DLL 5AD6FBB1 uzbrojony kontroler wykonał 1 atak, wysłał 25 wiadomości guarda i zaobserwował `isDefending` przez 160 klatek; gracz pozostał przy 40/40 HP, ale Goblin nie trafił podczas guarda. Skuteczna redukcja obrażeń nie jest potwierdzona. Konfiguracja `allow_combat_control:true` jest wymagana.

#### Uzupełnienia v1.0.0-completion (eksperymentalne, RUNTIME REQUIRED)

- `visual_diagnostics`: dla `zCVobLight`, `zCVobSound` i `zCPFXControler` odpowiedź `inspect` zawiera `effect` (zasięg i stan światła, nazwa/promień/głośność dźwięku, nazwa efektu cząsteczek) oraz `camera_distance`. Tryb `scan` ma budżet czasowy `budget_ms` (1–50, domyślnie 10), wznawianie przez `cursor`/`next_cursor` (`partial`, `budget_exhausted`) i filtr `finding_code`.
- `test_setup`: nowe akcje `remove_item` (`instance`, `amount`; używa wbudowanego usuwania z ekwipunku i potwierdza zmianę ilości), `set_daedalus_int` (`symbol`, `value`; tylko skalarne zmienne całkowite wymienione w `test_setup_symbols` w lokalnej konfiguracji, maks. 32) oraz `restore`, który cofa zarejestrowane zmiany od najnowszej (`undo` w rejestrze). Usunięcie przedmiotu cofa się przez utworzenie nowego przedmiotu tej samej instancji.
- `player_walk_to`: opcjonalne `route` (2–64 punkty `[x,y,z]` albo obiekty z `position`, np. `steps` z `waynet_route`) włącza `RouteTracker` we wtyczce: wtyczka kieruje postać do kolejnych punktów, a przy zejściu z trasy (`off_route_distance`, 50–3000, domyślnie 300) lub braku postępu (`stagnation_ms`) kończy ruch błędem `route_off_route` albo `route_stuck` z `route.terrain_probe` (raycast przeszkody przed postacią, wysokość podłoża tu i 120 jednostek dalej, nachylenie, klasa terenu). Brak teleportacji; sukces oznacza obserwowany ruch, a nie dowód przechodniości grafu.
- `player_move`: opcjonalne `expect_body_state` dla dowolnego kierunku oraz `direction:"keys"` z `keys` (1–2 nazwy z listy GAME_UP, GAME_DOWN, GAME_STRAFELEFT, GAME_STRAFERIGHT, GAME_SMOVE, GAME_SNEAK, GAME_SLOW) i obowiązkowym `expect_body_state`; sukces tylko, gdy stan ciała faktycznie wystąpił. Służy do prób pływania, nurkowania i wspinaczki bez przebudowy.
- `player_state.progression`: `guild` (`guild`, `true_guild`, `name`), księga czarów (`magic.spells`: `key_no`, `spell_id`, poziom, status, włączenie, zainwestowana mana, przedmiot runy lub zwoju; `in_cast`, `book_active`) oraz `ranged.munition_in_hand` i `ranged.weapon_mode`.
- Walka adaptacyjna: `tactics.telemetry` i zdarzenie `combat.action_outcome` łączą każdą decyzję z obserwowanym skutkiem (`hit_confirmed`, `animation_no_hit`, `block_no_damage`, `block_damage_taken`, `no_damage_during_threat`, `hit_despite_evasion` i inne) wraz z polem `inference` opisującym granicę wniosku. Skuteczności bloku i uniku to heurystyki.
- `script_trace` (82. komenda, domyślnie wyłączona: `allow_script_tracing`): akcje `status`, `start` (opcjonalne `tracepoints` z nazwami funkcji, `record_recent`), `stop`, `read` (`top`, `sort_by` = `calls`/`time`/`max_time`). Hak na `zCParser::DoStack` liczy wywołania funkcji głównego parsera, czas włącznie i głębokość, a tracepoint zapisuje stos wywołań (bez zatrzymywania gry). Założenie do potwierdzenia w grze: argument `DoStack` jest pozycją stosu symbolu (`GetStackPos`) funkcji, instancji lub prototypu; nazwy są `null`, gdy nie da się ich dopasować (jeśli w grze `top[0].function` jest zawsze `null`, to błąd P1 do poprawy). `start` waliduje `record_recent`, `reset` i `max_duration_ms` (1000–600000, domyślnie 60000) przed zmianą stanu; po upływie czasu śledzenie zatrzymuje się samo (`auto_stopped` w `status`). Ramki głębsze niż limit stosu są liczone, nie zapisywane (`depth` = ramki + przepełnienie).
- Walidacja żądań (`src/protocol/RequestEnvelope`): ucięty, zbyt duży (>64 KiB), nie-obiektowy lub bez `id`/`command` plik jest odrzucany i usuwany z kodami diagnostycznymi `malformed_request` / `request_too_large` / `invalid_request_identity`; kończące bajty NUL są ignorowane jako koniec danych.
- Audyt niezależny (kandydat `1.0.0-rc.cloud.1`): `ping.plugin_version` zwraca `1.0.0-rc.cloud.1` (wydanie v0.4.0 zwraca `0.4.0`); `id` żądania nie może kończyć się kropką; `test_setup` `restore` zwraca `skipped_world_changed_setup_ids` (wpisy z innego świata są pomijane) i `restore_error` per wiersz; `test_setup` odrzuca stałe i zmienne klas jako `set_daedalus_int`, a symbol przedmiotu musi dziedziczyć po `C_ITEM`; `player_walk_to` z trasą zgłasza `world_changed` po zmianie świata i `passage_scan_truncated`; `combat_status.target_hp_loss` obejmuje utratę zdrowia poprzednich celów po zmianie celu; talent kieszonkowca używa `NPC_TALENT_PICKPOCKET` (`pickpocket_legacy_slot` pokazuje stary indeks). Przy błędzie wewnętrznym etapu pompy bridge odpowiada `internal_error`/`monitor_failed` zamiast milczeć.
- `monitor` dla `target_type:"npc"` i `"player"` zwraca dodatkowo `behavior_analysis` (przenośny analizator `src/gameplay/NpcBehavior`): klasyfikacja (`moving`, `stationary_state_unchanged`, `stationary_state_changing`, `oscillating`, `state_cycling`, `dead`, `insufficient_samples`), długość ścieżki, przemieszczenie netto, najdłuższe okno bezruchu, liczba zmian stanu AI i rutyny oraz `findings` (np. `no_movement_state_unchanged`, `position_oscillation`, `state_cycling`). Każde znalezisko ma pole `inference` i jest heurystyką na próbkach, nie dowodem zawieszenia NPC (bezruch bywa zamierzony: sen, warta). Status: UNIT PASS, RUNTIME REQUIRED.
- `monitor` z `target_type:"performance"` (bez celu) próbkuje licznik czasu silnika: `frame_time_ms`, `fps`, `motion_factor`, maksymalny czas klatki w oknie, pamięć procesu (`working_set_bytes`, `private_bytes`) i `cpu_percent_of_one_core`; odpowiedź zawiera `performance` z percentylami (min, p50, p95, p99, max, odchylenie) policzonymi ze wszystkich klatek obserwowanych w czasie monitora (`src/diagnostics/SampleStats`). Pamięć i CPU dotyczą całego procesu Gothica; sam monitor dodaje niewielki koszt. Status: BUILD, UNIT PASS (statystyki), RUNTIME REQUIRED.
- Katalog parametrów: `docs/api-command-params.json` (generowany przez `tools/gen_command_params.py`, CI sprawdza aktualność) zawiera dla każdej komendy parametry z typami i zakresami (zakresy `boundedRequestInt` są dokładne, typy innych pól heurystyczne), wymagane flagi konfiguracji, kody błędów i handlery. Schematy kopert: `docs/schemas/request-envelope.schema.json` i `response-envelope.schema.json`.
- Konfiguracja: nieznane klucze w `ZenGinDevBridge.config.json` nie unieważniają pliku, ale `ping` zwraca `config_warnings` z kodem `unknown_key` i podpowiedzią najbliższego znanego klucza (np. literówka w `allow_player_control`).
- Narzędzie `client/powershell/Measure-DevBridgeLatency.ps1` mierzy opóźnienie ścieżki klienta (percentyle) dla wybranej komendy; wynik obejmuje start procesu PowerShell i operacje na plikach.
- `waynet_route`: opcjonalne `avoid_edges` (do 64 par `[od, do]` nazw punktów; krawędź jest blokowana w obu kierunkach, do ponownego planowania po zablokowanym odcinku) oraz `include_passages:true` z `passage_radius` (50–500, domyślnie 150): odpowiedź zawiera `passages` (drzwi `oCMobDoor` i drabiny `oCMobLadder` skojarzone z krawędziami trasy na podstawie odległości od odcinka, z `vob_id`, rodzajem, `step_index` i `suggested_command:"vob_interact"`) oraz `passage_scan`. Skojarzenie jest geometryczną heurystyką, bo WayNet nie zawiera informacji o przejściach.
- `player_walk_to` z `route`: opcjonalne `replan` (`max_replans` 1–5, `passage_policy` `report` albo `avoid`, `passage_radius`); wymaga wpisów trasy z nazwami (kroki `waynet_route`). Po `route_stuck`/`route_off_route` przenośny `RouteSupervisor` blokuje nieudaną krawędź i planuje od najbliższego punktu do celu trasy, bez teleportu; historia jest w `route.replans`. Pierwsza porażka na krawędzi z drzwiami lub drabiną (`passage_policy:"report"`) kończy ruch kodem `route_blocked_by_passage` z `route.blocked_passage`: gracz może użyć `vob_interact` (otwarcie drzwi, wejście na drabinę) i ponowić marsz; przy `avoid` krawędź jest od razu omijana. Kody końcowe: `route_no_alternative`, `route_replan_limit`. Status: BUILD, UNIT PASS (symulowane grafy), RUNTIME REQUIRED.
- `player_walk_to` z `follow` (`target_vob_id`, `min_distance` 100–2000, `max_distance` 150–4000, `lost_after_ms`; `duration_ms` ogranicza czas; bez `route`/`target`/`waypoint`): gracz idzie za NPC z histerezą (rusza po przekroczeniu `max_distance`, zatrzymuje się przy `min_distance`). Pozycja celu jest odświeżana co 200 ms przez weryfikację uchwytu; sukces `follow_completed`, utrata lub śmierć celu: `follow_target_lost`. Odpowiedź zawiera `follow` z czasem marszu i postoju. Status: BUILD, UNIT PASS, RUNTIME REQUIRED.
- `monitor` NPC z `reference_vob` (np. gracz) zwraca `escort_analysis` (`stayed_close`, `lagged`, `left_behind`, `npc_missing`); to obserwacja odległości, wtyczka nie wydaje NPC poleceń.
- `Invoke-DevBridgeRoute.ps1 -MaximumReplans N` (0–5, domyślnie 0): po `movement_stalled`/`movement_timeout` odcinka klient blokuje krawędź (`avoid_edges`), znajduje najbliższy punkt (`waynet_nearest`) i planuje nową trasę; nigdy po walce, obrażeniach lub śmierci. Raport zawiera `replans`.
- Sekwencje v2: patrz [SEQUENCES-V2.md](SEQUENCES-V2.md).

#### `visual_diagnostics` — diagnostyka wizualizacji VOb-a (v0.7.0, tylko odczyt)

Komenda `visual_diagnostics` (81. komenda, protokół 1 bez zmian) niczego nie zmienia i nie renderuje. Tryb `inspect` (domyślny) wymaga `vob_id` albo `name` i zwraca nazwę, klasę i rodzaj wizualizacji, flagi `showVisual`/alfa, surowe `lastTimeDrawn`, dla `zCModel` także aktywne animacje, liczbę bibliotek siatek i prototypów, oraz listę `findings` (np. `visual_hidden`, `alpha_zero`, `bbox_empty`, `model_without_mesh`). Tryb `scan` przegląda świat (`limit` 1–200, `max_scanned` 1–20000, `class_contains`, `only_warnings` domyślnie `true`) i zwraca zbiorcze `finding_counts`. Obserwacje są diagnostyczne: nie dowodzą, jak obiekt wygląda na ekranie (do tego służy `screenshot`). Odpowiedź ma `verified_in_game:false`; znaczenie `lastTimeDrawn` wymaga potwierdzenia w Gothicu.

```json
{"command":"visual_diagnostics","mode":"inspect","name":"ORCWARRIOR_1"}
{"command":"visual_diagnostics","mode":"scan","class_contains":"oCNpc","limit":20}
```

#### `test_setup` — przygotowanie warunków testowych (v0.6.5, eksperymentalne)

Komenda `test_setup` (80. komenda, protokół 1 bez zmian) jest domyślnie wyłączona i wymaga `allow_test_setup:true` w lokalnej konfiguracji oraz `capabilities.mutating.test_setup:true` w `ping`. Służy wyłącznie do ustawienia warunków początkowych scenariusza; nie zmienia wyniku testowanych mechanizmów (nie zabija, nie wymusza trafień, nie ustawia flag zadań). Każda zmiana trafia do rejestru i zdarzenia `testsetup.applied`, a odpowiedź zawiera `test_setup:true` i `natural_gameplay:false`, aby odróżnić przygotowanie od naturalnej rozgrywki. Podczas aktywnej walki komenda jest odrzucana jako `operation_busy`.

```json
{"command":"test_setup","action":"set_time","day":2,"hour":8,"minute":30}
{"command":"test_setup","action":"set_attribute","attribute":"mana","value":50}
{"command":"test_setup","action":"give_item","instance":"ITMI_GOLD","amount":100}
{"command":"test_setup","action":"status"}
```

`set_time` wymaga `hour` (0–23) i `minute` (0–59), a `day` jest opcjonalny; odpowiedź podaje czas przed i po zmianie, a rutyny NPC reagują później. `set_attribute` dotyczy tylko bohatera i przyjmuje `hitpoints`, `hitpoints_max`, `mana`, `mana_max`, `strength`, `dexterity` (wartość 0–100000, HP co najmniej 1). `give_item` tworzy przedmiot przez `PutInInv`, ale tylko dla symbolu Daedalus będącego instancją `C_ITEM`; `amount` ma zakres 1–1000. `status` jest odczytem i zwraca do 128 ostatnich wpisów rejestru oraz `natural_gameplay_confirmed:true`, gdy rejestr jest pusty. Zachowanie w Gothic II jest niezweryfikowane. Nie tworzy się jeszcze NPC ani obiektów świata i nie usuwa obiektów.

Na lokalnym kandydacie 2CD77EBC (SHA-256 `2CD77EBC7FB039B646431F9530F0192311285D9A3309B59B274385A9373289FE`) runtime w Gothicu potwierdził pokonanie `YGOBBO_GREEN`: cztery trafienia po 5 HP, 7 prób ataku, 20→0 HP, 24,481 ms, gracz 40→35 HP po jednym kontrataku i `input_released:true`. W tej walce odnotowano 3 próby bloku, 3 obserwacje obrony i 448 klatek ataku celu podczas obrony, w tym 220 w zasięgu; jedyny zarejestrowany cios Goblina rozstrzygnął się przy `victim_defending_at_resolution:false`. Pokonanie i kontratak są potwierdzone; skuteczna mitigacja bloku nadal nie jest potwierdzona.
W runtime F2A7CD6C (SHA-256 `F2A7CD6C0AD930D881CD0D49213A55EB8AA5649A6AD3254A12F0F1BACC053642`) kontroler pokonał `YGOBBO_GREEN` w 26,773 ms: 7 prób, 4 potwierdzone trafienia, gracz 40/40 HP. Zarejestrowano 3 próby guarda, 496 klatek ataków celu podczas obrony (226 w zasięgu), bez obrażeń gracza i bez `combat.parry_effect`; konkretny zablokowany cios pozostaje niepotwierdzony. Po D378F355 usunięto dodatkowe 3 s oczekiwania po zamknięciu guarda; aktualizacja kontrolera wznawia się po 50 ms.
Na tej samej DLL sekwencja `equipment-change.pl.json` w izolowanym slocie 10 przeszła 7/7 kroków w 15,561 ms. Odczyty silnika potwierdziły equip, dobycie, schowanie i `inventory_unequip` z `result_confirmed:true`; końcowa lista zawierała 1 `ITMW_1H_VLK_DAGGER`, `equipped_weapon:null` i `weapon_drawn_estimate:false`. Runner zapisał raport, końcowy ping przeszedł, a 60 plików zapisów pozostało bez zmian.
Sekwencja `combat-smoke.pl.json` na F2A7CD6C przeszła 8/8 kroków w 30,416 ms: `SHEEP` w2-v2 10→5 HP po jednym trafieniu. `combat.damage_resolved` z hooka `oCNpc::OnDamage` potwierdziło 5 HP; kontroler zakończył przez `first_hit`, `input_released:true`, gracz pozostał 40/40 HP. Zdarzenia zatrzymano, końcowy ping przeszedł, a sloty pozostały bez zmian.

Na wcześniejszym kandydacie 1108FAC1 kontroler ustawił `waiting_for_player_recovery` w 3 z 20 odczytów statusu, po czym wznowił ataki. W izolowanym Gothicu pokonał cel w 10,198 ms: 4 trafienia po 5 HP z 6 prób, 20→0 HP; gracz zakończył z 40/40 HP i `input_released:true`. Nie otrzymał obrażeń, więc pojedyncza próba bloku nie potwierdziła redukcji obrażeń. SHA-256 tej DLL: `1108FAC1AFFC1E4D6256C6BB3D155C4093599354ACE3C0AF6D70403AB3A53F0A`.

Na wcześniejszej DLL 50550C81 `combat_engage` pokonał cel w 6,991 ms: 4 trafienia w 4 próbach, 100 klatek AI i 20→0 HP; gracz zachował 40/40 HP, nie otrzymał obrażeń, a wejście zwolniono. `waiting_for_player_recovery` wystąpił w 1/15 próbek. Na poprzedniej DLL D3941B21 wejście `GAME_PARADE` zostało przetworzone, ale nie uruchomiło stanu obrony. Na wcześniejszej DLL 5AD6FBB1 kontroler wysłał po ostatnim ataku 25 wiadomości `EV_PARADE`; `isDefending` obserwowano przez 160 klatek, a gracz zachował 40/40 HP. Goblin nie zadał ciosu w oknie obrony, więc redukcja obrażeń pozostaje niepotwierdzona. SHA-256 wcześniejszej DLL: `5AD6FBB1946162DE396E2F143547D0748CE8164DC27861B57BF3F6E3ACE692EC`.

Na buildzie 57514702 izolowany runtime w Gothicu potwierdził wczesny odczyt PREHIT i wysłanie EV_PARADE z hooka before_engine_ai po wejściu w zasięg guarda. Jedna próba wysłała 11 wiadomości, a silnik zgłosił isDefending przez 177 klatek; bohater pozostał przy 40/40 HP, Goblin przy 20/20 HP, a żaden cios nie rozstrzygnął się podczas guarda. Kontroler zakończył się po 4,648 ms z reason:max_attack_attempts i input_released:true; następny ping działał. To potwierdza wczesne wysłanie oraz obserwację obrony, lecz nie redukcję obrażeń ani pokonanie celu na tej DLL. SHA-256: 57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C.

Na historycznej DLL B9F0E1E9, SHA-256 B9F0E1E9978D3051921331CD09F3989BA48158630BD1DEBDF3A1878FF92DBC96, izolowany runtime wykrył PREHIT na move 12 i wysłał EV_PARADE przed kolejną klatką AI. Na move 13/COMBOZONE Goblin trafił gracza za 5 HP, a gracz trafił Goblina za 5 HP w tym samym oknie; obrażenia przeciwnika rozstrzygnęły się przy victim_defending_at_resolution:false. Później zarejestrowano 3 wiadomości EV_PARADE, 51 klatek isDefending/PARADE i 0 obrażeń rozstrzygniętych podczas obrony. Wynik: 1 próba ataku, 1 próba bloku, 4,100 ms, max_attack_attempts, input_released:true; późniejszy ping działał. To nie potwierdza redukcji obrażeń ani pokonania celu.

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","max_duration_seconds":45,"max_attack_attempts":20,"required_hits":1,"minimum_player_health":1,"no_progress_seconds":12,"stop_condition":"first_hit"}
```

`max_duration_seconds` ma zakres 5–120 (domyślnie 45), `max_attack_attempts` 1–100 (domyślnie 20), `required_hits` 1–50, `minimum_player_health` 1–100000, a `no_progress_seconds` 3–30. `stop_condition` przyjmuje `first_hit`, `hit_count`, `target_neutralized` albo `target_defeated`; `target_defeated` jest aliasem neutralizacji, która obejmuje śmierć lub ogłuszenie. Wynik rozdziela `attack_attempts`, `confirmed_player_hits`, `target_hp_loss`, status celu, zdrowie gracza, `reason` i `input_released`. Sukces wymaga osiągnięcia warunku stopu; samo uruchomienie kontrolera ani wywołanie wejścia nie jest sukcesem.

`combat_status` bez pól zwraca aktywny lub ostatni wynik, a opcjonalny `combat_id` wybiera konkretną aktywną lub ostatnią walkę. `combat_cancel` opcjonalnie przyjmuje `combat_id`; anulowanie kończy kontroler i raportuje `input_released:true`. Gdy nic nie działa, zwraca `status:"idle"`, `cancelled:false` i `input_released:true`. Na DLL 43D4 runtime potwierdził anulowanie aktywnej walki przed atakiem (0 ataków i trafień, gracz 40/40 HP, wejście zwolnione; następny `ping` działał) oraz timeout 5 s po 5,009 s (0 ataków i trafień, 40/40 HP, wejście zwolnione; kolejny `ping` działał).

Przed pierwszą próbą ataku kontroler wykonuje krótką obserwację początkową. Odpowiedź startowa i zdarzenie `combat.controller_started` podają `opening_observation_ms`: maksymalnie 1500 ms, ograniczone połową `no_progress_seconds`. Dodatkowo, gdy dobyta broń i dystans na to pozwalają, kontroler może czekać do 8 s na pierwszą animację ataku celu; status wtedy raportuje `action_state:"waiting_for_target_windup"`. Wynik `combat_status` i końcowy wynik walki raportują liczniki `block_incoming_attack_frames_while_defending` oraz `block_incoming_attack_frames_in_guard_range`. Są to liczniki nakładania się obserwowanych klatek ataku, obrony i zasięgu; nie są liczbą zablokowanych trafień.

#### Taktyki adaptacyjne `combat_engage` (v0.4.5, eksperymentalne)

Opcjonalne pole `tactics` przyjmuje `legacy` (domyślnie, dotychczasowa ścieżka bez zmian) albo `adaptive`. Tryb `adaptive` jest nieweryfikowany w Gothic II i działa tylko po jawnym wskazaniu. Pozostałe pola są dozwolone wyłącznie z `tactics:"adaptive"`; w innym przypadku żądanie kończy się `invalid_request`.

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","tactics":"adaptive","target_vob_ids":["<other_npc_vob_id>"],"attack_style":"forward","combo_max_steps":2,"allow_block":true,"allow_dodge":true,"allow_retreat":true,"allow_strafe":true,"allow_combo":true,"allow_counterattack":true}
```

`attack_style` przyjmuje `forward`, `left`, `right` albo `alternate` (kierunek ataku przez `GAME_UP`, `GAME_LEFT`, `GAME_RIGHT`; mapowanie na ataki silnika jest niepotwierdzone). `combo_max_steps` ma zakres 1–4 (domyślnie 2). `target_vob_ids` to maksymalnie 8 dodatkowych NPC; kontroler zmienia cel po śmierci lub ogłuszeniu bieżącego albo po wyraźnej przewadze innego kandydata (zagrażający atakujący gracza ma pierwszeństwo, przerwa między zmianami 2 s). Pozostałe flagi `allow_*` mają domyślnie wartość `true` i wyłączają odpowiednie zachowania.

Odpowiedź startowa podaje `tactics` i `tactics_status:"experimental_unverified"`. `combat_status` i wynik końcowy zawierają obiekt `tactics` z licznikami `target_switches`, `combo_attacks`, `counterattacks`, `dodges`, `retreats`, `strafes`, `deadlock_escalations` oraz `last_decision` i `last_decision_reason`. Nowe zdarzenia: `combat.tactical_decision`, `combat.target_switched`, `combat.deadlock_suspected`. Zakleszczenie (brak zmiany trafień, HP i dystansu w oknie równym jednej trzeciej `no_progress_seconds`) eskaluje najpierw do okrążania, potem do odwrotu; istniejący limit `no_progress` nadal kończy walkę. Przeciwnicy typu potwór są domyślnie traktowani jako niepodatni na parowanie, więc kontroler woli unik; założenie wymaga potwierdzenia. Liczba komend API (79) i protokół 1 nie zmieniają się.

Na DLL F2A7CD6C sekwencja `combat-cancel.pl.json` anulowała aktywny kontroler przed pierwszym atakiem: `combat_cancel` zwróciło `cancelled:true`, `input_released:true`, 0 prób i 0 trafień; gracz zachował 40/40 HP. Późniejsze `combat_status` zwróciło `status:"cancelled"` i `input_released:true` z `ok:false`, ponieważ cel walki nie został osiągnięty. Odpowiedź `combat_cancel` sama ma `ok:true`; klient sekwencji może asertywnie sprawdzić jej zagnieżdżone `result`.

Na DLL F2A7CD6C kontroler z limitem `max_duration_seconds:5` na żywej owcy zakończył się po 5,011 ms wynikiem `status:"timed_out"`, `reason:"timed_out"`, 2 próbami i 0 trafień. Owca pozostała 10/10 HP, gracz 40/40 HP, `input_released:true`; kolejny `ping` działał.

### Wyposażenie, handel i interaktywne obiekty

`inventory_equip`, `inventory_unequip` i `item_drop` przyjmują `instance_id` z `inventory_list` oraz opcjonalny `name_id` jako dodatkowe sprawdzenie tożsamości przedmiotu. Wymagają `allow_world_interactions:true`. `inventory_equip` i `item_drop` używają standardowych komunikatów `oCMsgManipulate::EV_EQUIPITEM` i `oCMsgManipulate::EV_DROPVOB`; `inventory_unequip` wywołuje `oCNpc::UnequipItem`. Sprawdź zmianę przez `inventory_list`, `player_state` albo wyszukanie VOba. Wyposażenie respektuje `CanUse`. Przed zdjęciem dobytej broni użyj `weapon_sheath`: `inventory_unequip` nie usuwa przedmiotu z dłoni.

```json
{"command":"inventory_equip","instance_id":1001,"name_id":"ITMW_TEST_SWORD"}
```

`trade_state` odczytuje aktywność widoku, sekcję, liczbę transferów, uczestników, złoto gracza i ewentualny oczekujący transfer. Pola `item_rows_available` oraz `transaction_controls_available` opisują dostępność kontrolek silnika; nie zastępują osobnych komend handlu. `trade_items` zwraca stronicowane wiersze z `row_index`, `instance_id`, `name_id`, nazwą, liczbą, wartością i zaznaczeniem; `side` przyjmuje `npc` albo `player`, a `offset` i `limit` ograniczają wynik. Przed odczytem strony gracza API rozwija ewentualny ekwipunek pozostawiony przez zapis w spakowanej reprezentacji przy użyciu silnikowego `UnpackAllItems`; `trade_transfer` wykonuje to samo przed weryfikacją wiersza. `trade_transfer` wymaga `side`, `row_index` i `instance_id`, opcjonalnie `name_id`, oraz `amount`; weryfikuje tożsamość wiersza i etapuje jeden transfer. Przed kolejnym transferem trzeba użyć `trade_commit` albo `trade_cancel`. `trade_commit` potwierdza zmianę liczby przedmiotów na podstawie stanu ekwipunku, a `trade_cancel` próbuje odwrócić oczekujący transfer i wysyła do silnika Escape, aby zamknąć widok handlu. Pole `trade_active_after` jest natychmiastową obserwacją menedżera dialogów; może być przejściowe, więc przed następną operacją odczytaj ponownie `trade_state` i otwórz handel zwykłą ścieżką dialogu, jeśli widok jest zamknięty. Transfer, commit i cancel wymagają `allow_dialogue_control:true` oraz `allow_world_interactions:true`; nie wykonuj ich ponownie automatycznie.

Na buildzie 43D4 runtime Gothicu z handlarzem Orlanem potwierdził sprzedaż sztyletu i commit: ekwipunek gracza 1→0, złoto 0→1, oferta NPC 1→2. Kupno jednej strzały zmieniło zapas NPC 21→20, ekwipunek gracza 0→1 i złoto 1→0; trade_cancel cofnął zakup (NPC 20→21, gracz 1→0, złoto 0→1) i zamknął handel. Na wcześniejszym buildzie 883D anulowanie sprzedaży nie powiodło się z powodu braku złota na transfer odwrotny, po czym commit potwierdził sprzedaż. Rollback sprzedaży należy sprawdzić z odpowiednim zapasem złota. Handlu nie powtórzono na B9F0E1E9. Późniejszy runtime na kandydacie 6DAC53FE zaliczył sekwencję Orlana 23/23: sprzedaż z commit (sztylet 1→0, złoto 0→1) oraz kupno z commit (strzały NPC 21→20, gracz 0→1, złoto 1→0). Rollbacku sprzedaży nie testowano na tej DLL.

`mob_inspect` i `lock_state` wymagają dokładnie jednego z pól `name` albo `vob_id`. `mob_inspect` odczytuje stan, schemat, funkcje stanu, zajętość, użytkowników i dostępność obiektu `oCMobInter`. Dla mobów raportuje też `configured_trigger_target`, `resolved_trigger_target` oraz `trigger_target_resolution` (`not_configured`, `resolved_by_name` albo `unresolved`). Podczas rejestrowania zdarzeń udana inspekcja emituje `world.mob_observed` z tym snapshotem. `lock_state` wymaga obiektu pochodnego od `oCMobLockable` i dodatkowo raportuje blokadę, wymagany klucz oraz ocenę `CanOpen`. Pole `pick_sequence_disclosed` jest zawsze `false`; API nie podaje kombinacji zamka ani nie wykonuje wytrychu. Historia interakcji jest niedostępna.

### Triggery

`trigger_search` obsługuje `name_contains` i `class_contains` do 128 znaków, `limit` 1–100 (domyślnie 25), `offset` 0–100000 oraz `scan_limit` 1–200000 (domyślnie 20000). Skan ma wewnętrzny limit 15 ms i może zwrócić częściowe wyniki (`scan_truncated`, `scan_time_limited`). Wyniki zawierają uchwyt VOba, nazwę, klasę, pozycję i skonfigurowany cel.

`trigger_inspect` wymaga dokładnie jednego `name` albo `vob_id`. Dla triggerów raportuje dostępne filtry, liczniki i opóźnienia, lecz `activation_history_available:false` i `dynamic_script_links_enumerated:false`. Dla `zCCodeMaster` pole `code_master` zawiera nazwę celu porażki, flagi `order_relevant`, `untrigger_cancels` i `first_false_is_failure`, listę `configured_slaves` z indeksem, nazwą, rozwiązaną referencją VOba i wynikiem wyszukania po nazwie oraz liczniki `num_slaves_configured`, `num_slaves_triggered_raw` i `num_slaves_triggered_clamped`. `triggered_slave_vob_ids` przedstawia aktualną listę uchwytów silnika; `triggered_list_truncated` sygnalizuje wartość licznika poza bezpiecznym zakresem. Dla pozostałych klas `code_master` ma wartość `null`. Są to snapshoty konfiguracji i stanu, nie historia aktywacji; dynamiczne powiązania skryptowe nadal nie są enumerowane. Udana inspekcja podczas rejestrowania emituje `world.trigger_observed` jako snapshot. Inspekcja jest pasywna: nie aktywuje triggera ani movera. Nie istnieje komenda bezpośredniej aktywacji triggera.

### Zdarzenia w kandydacie v0.4.0

Podczas aktywnego rejestrowania udane jawne `journal_read` emituje `world.journal_observed` jako `result_observation`. Zdarzenie zawiera zakres strony oraz metadane tematów: tytuł, sekcję, status, liczbę wpisów i `entries_fingerprint`; nie zawiera tekstu wpisów. Pierwszy odczyt strony tworzy baseline. Zmiana tej samej strony emituje `world.journal_state_transition` z wartościami `before`, `after` i `observation_method:"journal_read_sampling"`. Cache identyfikuje stronę przez świat, sekcję, `offset` i `limit`, przechowuje maksymalnie 64 strony na sesję oraz resetuje się przy `events_start`/`events_stop`. Kategoria `journal_observation` jest zwracana przez `events_start`. Runtime Gothica na wcześniejszej DLL `B3F2EEF0` potwierdził dwa filtrowalne zdarzenia obserwacji po dwóch odczytach tej samej strony. Strona nie zmieniła się, więc emisja zdarzenia przejścia stanu pozostaje niepotwierdzona. Są to jawne próbki, dlatego zmiany między wywołaniami `journal_read` mogą zostać pominięte; tekst wpisów można pobrać osobnym odczytem. Nie dodano komendy API.

Hook `oCAniCtrl_Human::StartParadeEffects` emituje `combat.parry_effect`, gdy silnik wywoła efekt parowania dla bohatera. Dla aktywnego kontrolera i jego celu inkrementowany jest licznik `parry_effects` w `combat_state` i wyniku kontrolera; zdarzenie potwierdza wywołanie silnikowego efektu parowania, a HP i zdarzenia obrażeń nadal należy sprawdzić osobno.

Zdarzenia `combat.block_observed` i `combat.block_unconfirmed` zawierają `guard_release_reason`. Wartość `target_attack_recovered` oznacza, że kontroler zamknął guard po 3 s bez fight move celu należącego do fazy ataku, usunął własną oczekującą wiadomość parowania i wznowił aktualizację kontrolera po 50 ms; `guard_window_elapsed` oznacza upłynięcie pełnego okna guarda. Są to powody zamknięcia próby obrony, nie potwierdzenie sparowania.

`events_start` opcjonalnie przyjmuje `capacity` 32–2048; wartość domyślna to 256. Odpowiedź zawiera `supported_categories`, w tym `npc_ai_observation`. `events_read` nadal zwraca do 128 rekordów po `after_id` i może filtrować po dokładnym `type`. Zdarzenia obejmują cykl życia runtime/świata, próbkowane zmiany zdrowia, śmierci, ekwipunku i wyposażenia gracza, menu, pauzę, zapis/odczyt i dialogi, zgłoszone przez API próby działań, potwierdzone lub niepotwierdzone interakcje VObów, przetworzone próby bojowe oraz wpisy `combat.damage_resolved` z hooka silnika. Zdarzenie obrażeń zawiera m.in. `attacker_distance_at_resolution`, mierzone podczas obsługi hooka. Podczas aktywnego kontrolera zmiany fight move wybranego celu mogą emitować `combat.target_ai_frame_observed` jako obserwację klatki AI; próbka zawiera fazę hooka i stany warunków guarda. Udane wywołanie `npc_inspect` oraz `mob_inspect`/`lock_state`, `mover_inspect` i `trigger_inspect` podczas rejestrowania emitują odpowiednio `world.npc_observed`, `world.mob_observed`, `world.mover_observed` i `world.trigger_observed` w trybie `result_observation`; szczegóły zdarzenia zawierają snapshot inspekcji. Jeśli podpis AI zmieni się między kolejnymi snapshotami tego NPC w bieżącym okresie rejestrowania, `npc_inspect` dodatkowo emituje `world.npc_state_transition` z wartościami `before`, `after` i `observation_method=npc_inspect_sampling`. Podpis obejmuje stan życia, state ID/nazwę, rutynę, bieżącą/następną akcję, fazę, dostępną pozycję celu, tożsamość innych NPC/przedmiotu, waypoint, wroga/fokus oraz aktywną percepcję. Tożsamość referencji używa nazwy i klasy, bez ruchomej pozycji referowanego obiektu. Pamięć porównań obejmuje do 512 NPC na sesję i przy zapełnieniu usuwa najwcześniej zapisany baseline. Jest resetowana przy `events_start`/`events_stop`. To obserwacje na żądanie i porównania próbek, nie ciągła ani kompletna historia AI. Hooki `zCCodeMaster::OnTrigger` i `OnUntrigger` emitują `world.codemaster_callback` z liczbą i uchwytami aktywowanych elementów przed i po callbacku (`engine_hook`). Hooki działają tylko podczas rejestrowania; samo ich dodanie nie potwierdza aktywacji touchplate’u ani skutku triggera. `damage_history` ma osobny bufor 128 wpisów.

`capture_mode` rozróżnia `engine_hook`, `engine_frame_observation`, `controller_action_submission`, `periodic_state_observation`, `api_submission`, `result_observation` i `plugin_observation`. Zdarzenia próbkowane mogą pominąć krótkie stany; próba API nie jest potwierdzeniem skutku. Rejestr nie śledzi automatycznie wszystkich zmian AI/rutyn, transakcji handlowych, podnoszenia i upuszczania przedmiotów, aktywacji triggerów/moverów, wpisów dziennika ani wszystkich zdarzeń walki. W buforze zdarzeń można filtrować po typie; przepełnienie i licznik utraconych wpisów potwierdzono w izolowanym teście runtime, ale nie oznacza to pełnego pokrycia zdarzeń.

Zdarzenie combat.target_ai_frame_observed może dodatkowo zawierać player_defending, player_fight_move_id i player_health. Pozwala to odróżnić obserwację klatki celu i stan gracza od potwierdzonego zdarzenia obrażeń.

### Sekwencje testowe, trasy i watcher

`Invoke-DevBridgeTestSequence.ps1` czyta JSON `sequence_version:1` z 1–64 krokami. Każdy krok ma unikalne bezpieczne `id`, komendę z listy klienta i `timeout_seconds` 1–120. Sekwencja ma globalny `max_duration_seconds` 1–1800 oraz logiczne `requires_mutations`. Runner obsługuje także `trade_items`, `trade_transfer`, `trade_commit` i `trade_cancel`; `trade_items` może być użyte jako odczyt w `wait_for`, a transfer, commit i cancel wymagają `-AllowMutations` i nie mogą być automatycznie ponawiane. Krok może zawierać obiekt `payload`, asercje (`equals`, `not_equals`, `exists`, `contains`, `greater_than`, `less_than`, `truthy`), `expect_error_code`, `run_if`, `continue_on_failure` i maksymalnie dwie ponowne próby błędu transportu. Mutujących kroków nie można automatycznie ponawiać. `run_if` i obiekty `{"$ref":"stepId.path"}` pozwalają warunkowo odwołać się do wcześniejszej odpowiedzi; nie wykonuje się dowolnego kodu. Podczas `wait_for` wynik terminalny `combat_status` (`completed`, `cancelled`, `timed_out` lub `failed`) jest sprawdzany względem zadanych asercji nawet wtedy, gdy odpowiedź ma `ok:false`; oczekiwany stan może przejść, a nieoczekiwany terminalny stan kończy krok jako `FAIL`. Parametr `-CancelFile` anuluje sekwencję, gdy wskazany plik utworzy zewnętrzny proces. Sygnał jest przekazywany do aktywnego żądania; odebrana odpowiedź pozostaje w raporcie, a następne kroki są pomijane. Gdy anulowanie wygra wyścig z odpowiedzią silnika, krok otrzymuje `CANCELLED`; jeśli żądanie nie odpowie w ciągu 3 s, runner kończy bieżący krok i raportuje anulowanie. Plik sygnału nie jest usuwany automatycznie, a runner nie rozstrzyga wyniku działania w grze, które nie odpowiedziało. Wyniki kroków obejmują `PASS`, `FAIL`, `TIMEOUT`, `CANCELLED`, `SKIPPED`, `UNAVAILABLE` i `ERROR`; skrócone podsumowanie ma dodatkowe pole licznika `cancelled`.

```powershell
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot 'C:\Games\Gothic II' -ValidateOnly
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot 'C:\Games\Gothic II' -ResultPath .\diagnostic-report.json
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot 'C:\Games\Gothic II' -CancelFile .\cancel-sequence.flag -ResultPath .\diagnostic-report.json
```

Aby anulować, utwórz `cancel-sequence.flag` z innego procesu; runner i klient nie usuwają pliku sygnału.

`world-interaction-and-save.json` zawiera warunkowe utworzenie zapisu w slocie 9, jeśli slot jest pusty. Uruchamiaj go wyłącznie w dedykowanym testbedzie, w którym slot 9 jest przeznaczony na testy. `combat-smoke-template.json` zawiera tekst zastępczy celu i nie jest gotowy do uruchomienia bez wskazania konkretnego bezpiecznego NPC. Każdą sekwencję sprawdź przez `-ValidateOnly`; mutacje dodatkowo wymagają `-AllowMutations`.

`Invoke-DevBridgeRoute.ps1` najpierw sprawdza `ping`, `game_state`, `player_state`, menu i waypointy, a potem planuje trasę przez `waynet_route`. `-PlanOnly` nie rusza postaci. Wykonanie wymaga `-Execute -AllowControl`, lokalnego `allow_player_control:true` i dostępnej kontroli. Jeżeli gracz jest oddalony od punktu startowego o więcej niż `Tolerance`, skrypt próbuje najpierw dojść do niego. Ograniczenia: `MaximumWaypoints` 1–32 (domyślnie 12), `DurationMs` 100–30000 (domyślnie 15000), `Tolerance` 20–1000, `StagnationMs` 500–10000, łączny czas 1–900 s. Po każdym pozornie osiągniętym odcinku wykonuje obowiązkowy odczyt `player_state`, także gdy `ObservationWindowMs=0`; wykryta śmierć lub nieprzytomność gracza, spadek HP albo rozpoczęcie walki oznacza niepowodzenie odcinka. Odpowiedź ruchu z `error_code=player_dead` albo udana odpowiedź `target_reached` z `player_health_end` równym zero oznacza nieudany odcinek i `player_died:true`, nawet jeśli kolejny odczyt stanu nie zgłasza śmierci. Wynik trasy zawiera `player_died` i `player_unconscious`; śmierć lub nieprzytomność nie mogą zostać zaliczone jako ukończenie. Po pierwszym niedojściu, timeoutcie lub błędzie skrypt zatrzymuje trasę i zapisuje pozycje, dystans, przyczynę, klatki AI i `input_released`; nie ponawia odcinka.

`Watch-DevBridgeSession.ps1` monitoruje jeden proces pod wybraną ścieżką w katalogu `System`, opcjonalnie zawężony przez `ProcessId`. `-Once` wykonuje pojedynczy odczyt, a `-DurationSeconds`, `-IntervalSeconds` i `-StartTimeoutSeconds` ograniczają obserwację. Raportuje PID/ścieżkę, czas CPU, pamięć, responsywność i wiek znacznika pluginu. Domyślnie pasywnie koreluje bieżące `request.json` i `response.json` po `id`, termin `expires_at_unix_ms` oraz znacznik anulowania; raportuje `request_pending`, `response_observed`, `cancellation_requested` albo `timeout_observed`. Timeout `save_load` jest opisany jako możliwe ładowanie/przejście, a nie potwierdzone zawieszenie. Pole `game_activity_state` rozróżnia stan jawnie zaobserwowany od niepewnej hipotezy. Opcjonalne `-LogPath` przyjmuje jedną lub więcej ścieżek do logów i raportuje dopisane linie jako możliwy błąd albo wskazówkę ładowania/przejścia; `-MaxLogBytes` ogranicza odczyt do 1 KiB–1 MiB na próbkę (domyślnie 64 KiB). Domyślnie watcher nie wysyła żądań API. Flaga `-ProbeApi` włącza okresowy, tylko odczytowy `ping`; `-ProbeIntervalSeconds` ustawia odstęp (domyślnie 10 s), a `-ProbeTimeoutSeconds` termin odpowiedzi (domyślnie 3 s). Probe używa zwykłej blokady klienta i nie nadpisuje istniejącego żądania ani odpowiedzi. Wynik zapisuje w polach `api_probe_state`, `api_probe_request_id`, `api_probe_response_relation`, `api_probe_ok`, `api_probe_plugin_version`, `api_probe_world_ready`, `api_probe_elapsed_ms` i `api_probe_note`. Przy timeoutcie wysyła znacznik anulowania i przez 3 s czeka na wynik; jeśli żądanie nadal oczekuje, pozostawia je i znacznik do obsłużenia przez plugin. Po `exit_observed` dla wybranego PID/ścieżki i potwierdzeniu braku innego procesu tej ścieżki watcher może usunąć wyłącznie własne wygasłe żądanie `ping` protokołu v1 i pasujący znacznik anulowania pod blokadą wymiany; obce żądania i blokady pozostawia bez zmian. Wynik cleanupu zapisuje w `api_probe_cleanup_state`, `api_probe_cleanup_request_id` i `api_probe_cleanup_note`. Timeout nadal nie dowodzi zawieszenia gry. Watcher nie zamyka ani nie restartuje procesu i nie wysyła telemetrii. Stary znacznik pluginu lub brak odpowiedzi sam w sobie nie dowodzi awarii gry.

### Błędy dodane w v0.4.0

| Kod błędu | Znaczenie |
| --- | --- |
| combat_target_unavailable | Uchwyt nie wskazuje dostępnego, żywego NPC w bieżącym świecie. |
| combat_target_not_focused | Pojedyncza akcja bojowa wskazuje cel, który nie jest aktywnym wrogiem ani fokusem. |
| combat_not_found | `combat_id` nie wskazuje aktywnej ani ostatniej walki. |
| weapon_unavailable / weapon_action_unavailable | Brak wyposażonej broni albo nieodpowiedni stan silnika do dobycia/schowania. |
| object_not_mob / object_not_lockable | VOb nie jest interaktywnym obiektem albo nie obsługuje diagnostyki zamka. |
| trigger_search_unavailable | Metadane klas triggerów nie są dostępne w silniku. |

Pozostałe błędy wejścia, uprawnień, blokad sterowania i zajętych operacji opisują sekcje powyżej i tabela błędów v0.3.0.

## Konfiguracja lokalna

Mapowanie scenario_dispatch.request_symbol musi wskazywać zapisywalną, skalarną globalną zmienną int. Każdy element status_symbols musi być skalarnym globalnym int; stała jest dopuszczalna dla odczytu statusu, lecz nie dla kolejki. Zmienne klasowe, tablice i typy inne niż int są odrzucane przed GetValue lub SetValue kodem configured_symbol_type_mismatch. Stała kolejka zwraca configured_symbol_not_writable. daedalus_read może odczytać stałe, ale nie odczytuje wartości zmiennych klasowych bez kontekstu instancji.

Utwórz `<game-root>\ZenGinDevBridge.config.json` tylko wtedy, gdy potrzebujesz zmienić domyślny katalog wymiany lub włączyć komendę zmieniającą stan. Plik nie może przekraczać 16 KiB i obsługuje następujący format:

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
      "allow_combat_control": false,
      "allow_test_setup": false,
      "allow_script_tracing": false,
      "test_setup_symbols": [],
      "scenario_dispatch": {
        "request_symbol": "BRIDGE_SCENARIO_REQUEST",
        "scenarios": {"example_step": 1},
        "status_symbols": {"queue_value": "BRIDGE_QUEUE_VALUE"}
      }
    }

`exchange_directory` musi być pojedynczą nazwą katalogu w katalogu głównym gry; ścieżki bezwzględne i przejścia do katalogu nadrzędnego są odrzucane. Zmiany kamery i scenariuszy są domyślnie wyłączone. Nazwy scenariuszy, identyfikatory i symbole Daedalusa przechowuj w tym lokalnym pliku; nie dodawaj mapowań zależnych od środowiska do repozytorium. Jeśli pliku nie można odczytać lub zweryfikować, możliwości zmieniające stan są wyłączane, a przyczyna jest raportowana przez `ping` i heartbeat.

Konfiguracja pluginu jest wczytywana i buforowana przy pierwszym uruchomieniu hooka renderującego po starcie gry. Zmiany pliku nie są stosowane w już działającym procesie — po każdej edycji zamknij grę i uruchom ją ponownie. Samo ponowne uruchomienie klienta PowerShell nie wystarczy.

Gdy `scenario_start` ma umieścić nowe żądanie w kolejce, plugin wyszukuje skonfigurowany symbol w parserze i przed odczytem lub zapisem sprawdza, czy jest skalarną zmienną całkowitoliczbową (`zPAR_TYPE_INT`, jeden element). Przy każdym odczycie przez `scenario_status` plugin sprawdza w ten sam sposób każdy skonfigurowany symbol statusu. Symbol kolejki `request_symbol` musi dodatkowo być zapisywalny, czyli nie może być stałą. Nieprawidłowy typ lub tablica zwraca `configured_symbol_type_mismatch`; stała kolejka zwraca `configured_symbol_not_writable`. `ping` potwierdza poprawność pliku konfiguracyjnego i obecność mapowań, ale nie potwierdza, że symbole istnieją lub mają poprawny typ w aktualnie załadowanym parserze.

## Zalecany sposób użycia przez agenta

1. Wywołaj `ping` i sprawdź `protocol_version`, `world_ready` oraz `capabilities`.
2. Do obserwacji używaj `vob`, `raycast`, `raycast_batch` lub `surface_grid`.
3. Przed `camera_set`, `scenario_start`, `player_teleport`, `player_turn`, `player_move` lub `player_walk_to` sprawdź odpowiednią możliwość (`capabilities`) i uzyskaj jawną zgodę użytkownika lub systemu wywołującego. `player_state` i `player_collision` są komendami diagnostycznymi.
4. Używaj unikalnego identyfikatora żądania, ustaw termin ważności i czekaj na odpowiedź z tym samym `id`.
5. Po przekroczeniu limitu czasu przez klienta zapisz `cancel.<id>` i zaczekaj na odpowiedź potwierdzającą anulowanie przed wysłaniem kolejnego żądania.
6. Po zmianie kamery wywołaj `camera_restore` i sprawdź wynik w polu `restored`.

Aby ustawić aktualny termin, w chwili tworzenia żądania oblicz czas Unix w milisekundach i dodaj do niego wybrany limit czasu. Nie używaj ponownie przykładowego terminu z tej dokumentacji.
