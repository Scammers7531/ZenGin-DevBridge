[🇵🇱 Polski](API.md) | [🇬🇧 English](API.en.md)

Wersja v0.9.0 rozszerza odpowiedź `player_navigate` o opcjonalne pola
`navigation.obstacle_samples`, `navigation.avoidance_steps` i
`navigation.observed_traversal_states`. Ostatnie pole zawiera próbkowane nazwy
stanów `jump`, `climb`, `swim` i `dive`. Przejście wymaga sprawdzenia pozycji.
Wynik `dynamic_obstacle` oznacza przekroczony czas oczekiwania na przeszkodę.
Szczegóły opisuje [nawigacja](NAVIGATION.md).

Katalog maszynowy, schematy i przykłady integracji v0.8.5 opisuje [przewodnik dostępu do API](API-ACCESSIBILITY.md). Natywny protokół i komendy pozostają bez zmian.

Narzędzia klienta v0.8.0 porównują raporty i odtwarzają scenariusze przez istniejące API. Protokół 1 i 85 komend pozostają bez zmian. Zobacz [przewodnik](ADVANCED-TESTING.md).

`menu_open` z `open_main_menu:true` i `confirm_open_main_menu:true` zleca otwarcie menu gry, gdy nie ma aktywnego menu. Wymaga `allow_menu_control:true` i stabilnego świata z żywym bohaterem. Odpowiedź `submitted` wymaga sprawdzenia `menu_state`. Zwykła aktywacja wybranej pozycji nadal wymaga `confirm_item_id`.

Wynik `save_status.last_operation` może zawierać `engine_load_returned` i `engine_load_method`, gdy zaobserwowano powrót z procedury ładowania silnika. Potwierdzenie procedury nie identyfikuje zawartości zapisu. Sprawdź również niezależne warunki stanu.

# Plikowe API DevBridge

Po przekroczeniu limitu klient podaje stan zewnętrznej obserwacji procesu i okna. Można ją wykonać osobno przez `Get-DevBridgeRuntimeHealth.ps1 -GameRoot $gameRoot`. Skrypt nie wysyła wejścia ani nie zmienia IPC. Lokalna migawka podaje wiek hooka renderowania i pompy, gdy plugin udostępnia dane. Zajętość silnika pozostaje nieznana. Nie ponawiaj automatycznie operacji zmieniających stan o niepotwierdzonym wyniku.

Jeżeli żądanie pozostało w katalogu IPC, klient zachowuje je i blokuje kolejne wysłanie. Poczekaj na odpowiedź o tym samym identyfikatorze. Gdy gra została zamknięta, sprawdź stan gry i upewnij się, że nie działa żaden klient, zanim ręcznie usuniesz wyłącznie potwierdzone, wygasłe żądanie oraz jego znacznik anulowania. Nie ponawiaj mutacji o nieznanym wyniku.

## Diagnostyka obrazu i audio v0.7.0

Wydanie udostępnia 85 komend i protokół 1. `resource_diagnostics` przyjmuje `names` z 1–16 nazwami zasobów i zwraca ich dostępność w VDFS. `audio_diagnostics` przyjmuje `limit` od 1 do 32 i opcjonalne `expected_sound`; zwraca próbkę dźwięków Miles oraz dane muzyki. Odczyty nie potwierdzają słyszalności. Rozszerzenia `visual_diagnostics` i `monitor`, przykłady, limity oraz interpretację wyników opisuje [przewodnik](VISUAL-AUDIO-DIAGNOSTICS.md).



## Rozszerzenia test_setup w v0.6.5

`set_guild` wymaga indeksu `guild` z tabeli gildii. `set_daedalus_float` i `set_daedalus_string` wymagają `symbol`, `value` i opcjonalnego `element_index` dla tablic. Tak jak `set_daedalus_int`, zapis wymagają lokalnej listy `test_setup_symbols` i zapisywalnego globalnego symbolu właściwego typu. Operacje są odrzucane podczas aktywnego sterowania. `restore` cofa obsługiwane wpisy dziennika. [Automatyzacja testów](AUTOMATED-TESTING.md) opisuje sekwencje i zestawy klienta.

## Diagnostyka v0.6.0

API zawiera 83 komendy i protokół 1. Nowe komendy `script_trace` i `visual_diagnostics` oraz rozszerzenia `monitor` i `npc_inspect` opisuje [przewodnik diagnostyki](SCRIPT-DIAGNOSTICS.md). Śledzenie wymaga `allow_script_tracing:true`. Dotychczasowy monitor bez `action` zachowuje swoje działanie.

`monitor` z `action:"start"` i `target_type:"journal"` obserwuje dziennik w tle. Minimalny odstęp wynosi 1000 ms, limit zmian 16. Próbka obejmuje do 64 tematów, 32 wpisów na temat i 256 wpisów łącznie. `truncated` wskazuje ograniczenie próbki. Przy aktywnym rejestrowaniu zmianę zgłasza `world.journal_state_transition`.

## Nawigacja v0.5.5

Nowa komenda `player_navigate` prowadzi bohatera do współrzędnych, waypointu
lub VObu. Opcjonalne podążanie wymaga celu NPC. Komenda wymaga
`allow_player_control:true`. Przykłady, parametry, anulowanie i ograniczenia
opisuje [nawigacja](NAVIGATION.md). Dotychczasowe 80 komend i protokół 1
pozostają dostępne. Wersja v0.5.5 dodaje jedną komendę, łącznie 81.
Pole `navigation.detour_loop_detected` w odpowiedzi `player_navigate` wskazuje,
czy kontroler wykrył powtarzane objazdy bez poprawy odległości do celu.
Dla obiektu interaktywnego powód `interaction_ready` oznacza gotowość
potwierdzoną po zatrzymaniu. Szczegóły podejścia opisuje [nawigacja](NAVIGATION.md).
Odpowiedź zawiera też `settlement_max_horizontal_step` i
`settlement_max_vertical_step` dla ostatniej fazy zatrzymywania. Po nieudanym
zatrzymaniu podejście do obiektu może ponowić ruch w granicach limitu prób.

Wersja protokołu: **1**. Jest to lokalny protokół plikowy obsługujący jedno żądanie naraz. Plugin odczytuje żądania w ramach hooka renderującego Gothica; nie otwiera portu sieciowego.

Wydanie v0.5.0 obejmuje 80 komend i protokół 1. Zachowano 79 nazw z v0.4.5. Zgodność routingu i wybranych kontraktów sprawdzono w grze, a pełna równoważność zachowania wszystkich operacji pozostaje częściowo potwierdzona. Szczegóły zawiera [macierz](archive/v0.5.0/V0.5.0-TEST-COVERAGE.md).

Historycznie wydanie v0.4.0 zachowuje 57 komend v0.3.0 i dodaje 22, łącznie 79. Macierz dokumentuje osobne dowody runtime dla 51 komend; routing mock 79/79 nie oznacza semantycznego przetestowania wszystkich komend w Gothicu. Ograniczenia i wyniki przypisane do konkretnych kompilacji opisuje [raport testbedu](archive/testbed/TESTBED-STATUS.md).

## Konfiguracja testowa v0.5.0

Nowa komenda `test_setup` jest domyślnie wyłączona. Opis działań, zabezpieczeń i profili zawiera [Konfiguracja scenariuszy](TEST-SETUP.md). Opcjonalne `hit_chance` ustawia procentową wartość silnika dla czterech talentów bojowych. Działanie set_daedalus_int przyjmuje jawny element_index dla dozwolonych tablic całkowitych. Protokół pozostaje w wersji 1. Łącznie dostępnych jest 80 komend.

## Rozszerzenia v0.5.0

`weapon_draw` przyjmuje opcjonalne `weapon_type:"bow"` lub `"crossbow"` do wybrania wyposażonej broni dystansowej. Bez pola zachowuje dotychczasowe zachowanie. Brak zgodnej broni zwraca `weapon_unavailable`. Odpowiedź `target_mode_requested` opisuje żądany tryb, a skutek trzeba sprawdzić w stanie gracza.

~~~json
{"command":"weapon_draw","weapon_type":"bow"}
~~~

`inventory_use` z `ready_spell:true` przygotowuje zarejestrowaną runę lub zwój przez silnik. Wymaga `allow_world_interactions:true`. Gdy kilka przedmiotów ma ten sam identyfikator zaklęcia, żądanie zwraca `ambiguous_spell`. Wynik zgłoszenia nie potwierdza rzucenia zaklęcia. Stan aktywnego zaklęcia odczytaj w `player_state`.

Jeśli przedmiot zwraca `spell_not_registered`, najpierw wyposaż go przez `inventory_equip`, odczekaj na aktualizację księgi i ponów `inventory_use` z `ready_spell:true`. W izolowanej próbie na DLL v0.5.0 ta kolejność umożliwiła użycie zwoju. Zużytego zwoju nie można później usunąć z ekwipunku przez `remove_item`.

`player_state` dodaje `body_state` z identyfikatorem, nazwą, kategorią, flagami i modyfikatorami stanu ciała. `progression` zawiera odczyty poziomu, doświadczenia, atrybutów, talentów, gildii, magii i wyposażenia. Dane magii i wyposażenia wymagają weryfikacji w grze.

Eksperymentalne `player_move` przyjmuje `jump_forward` i `sneak_forward`. Wynik obejmuje `modifier_effect_observed`, `body_state_before`, `body_state_after` i `body_states_observed`. Brak oczekiwanego stanu zwraca `expected_body_state_not_observed`. Sprawdzaj również `distance_moved`.

Kierunek `keys` wymaga tablicy `keys` z jednym lub dwoma nazwami z listy GAME_UP, GAME_DOWN, GAME_STRAFELEFT, GAME_STRAFERIGHT, GAME_SMOVE, GAME_SNEAK, GAME_SLOW oraz pola `expect_body_state` z nazwą znanego stanu. Eksperymentalne GAME_ACTION wymaga `allow_world_interactions:true` i przygotowanego zaklęcia albo jawnego uchwytu drabiny opisanego poniżej. Przy tym wejściu można zamiast stanu ciała podać `expect_mana_decrease:true`. Wynik zawiera `mana_before`, `mana_after` i `mana_decrease_observed`. Końcowa obserwacja obejmuje także stabilizację pozycji po zwolnieniu wejścia. Spadek many nie potwierdza samodzielnie skutku zaklęcia. Wejście zaklęcia trwa najwyżej 3000 ms. Sterowanie wymaga `allow_player_control:true`. Przykładowe żądanie

~~~json
{"command":"player_move","direction":"keys","keys":["GAME_UP","GAME_SNEAK"],"expect_body_state":"sneak","duration_ms":1500}
~~~

Do obsługi drabiny podaj `ladder_vob_id` z bieżącego `vob_search`, klawisze GAME_ACTION i GAME_UP albo GAME_DOWN oraz `expect_body_state:"climb"`. Wymagane są `allow_player_control:true` i `allow_world_interactions:true`. Czas jest ograniczony do 15000 ms. Plugin sprawdza klasę i bliskość drabiny; silnik rozstrzyga, czy bohater może się wspinać. Po zakończeniu wejście jest zwalniane. Stan `climb` bez zmiany wysokości nie potwierdza przejścia.

Opcjonalne `ladder_reverse_after_ms` zmienia kierunek w trakcie tej samej operacji, utrzymując GAME_ACTION. Wartość musi pozostawiać co najmniej 100 ms przed zmianą i po niej. Pole `ladder_reversed` informuje, czy wysłano zmianę kierunku.

~~~json
{"command":"player_move","direction":"keys","keys":["GAME_ACTION","GAME_UP"],"expect_body_state":"climb","duration_ms":4000,"ladder_vob_id":"w2-v43"}
~~~

Podczas wejścia plugin ustawia fokus na wskazanej drabinie. `ladder_interaction_observed` oznacza, że silnik zgłosił interakcję właśnie z nią, a `other_mob_interaction_observed` wykrywa inny obiekt. Zmiana na inny obiekt przerywa operację. Sprawdzaj także pozycję i `input_released`.

`ladder_interaction_frames`, `ladder_min_y` i `ladder_max_y` opisują klatki oraz zakres wysokości podczas interakcji ze wskazaną drabiną. Opcjonalne `ladder_pause_after_ms` i `ladder_pause_ms` wstrzymują kierunek przy zachowaniu GAME_ACTION, po czym go wznawiają. Oba pola są wymagane razem i nie można ich łączyć z `ladder_reverse_after_ms`. Flagi `ladder_pause_observed` i `ladder_resumed` opisują wysłane zmiany wejścia. Rzeczywiste zatrzymanie sprawdzaj na podstawie pozycji.

Opcjonalny `player_state.include_ledge_probe:true` udostępnia w `ledge_probe` wynik kontroli silnika, rodzaj skoku, geometrię krawędzi i progi wysokości. Sam wynik kontroli nie potwierdza wejścia. Eksperymentalne `player_move` z `direction:"jump_forward"` i `native_jump:"standing"` lub `"forward"` wywołuje normalną akcję skoku silnika. Pole `ledge_animations_observed` pokazuje zaobserwowane animacje, a `native_jump_ledge_kind` zawiera wynik kontroli silnika. Opcjonalne `include_ledge_animation:true` obserwuje animacje bez wywoływania skoku. Sprawdzaj końcową pozycję i powierzchnię, ponieważ animacja nie dowodzi dotarcia na górę.

~~~json
{"command":"player_move","direction":"jump_forward","native_jump":"standing","duration_ms":2000}
~~~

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
| client-owner.<id>.json | Proces, termin i komenda klienta, który trzyma blokadę. |
| unconfirmed.<id>.json | Zmiana stanu bez potwierdzonego wyniku; wstrzymuje kolejne zmiany stanu dołączonego klienta. `rejected_response` podaje powód, gdy odpowiedź przyszła, ale nie spełnia warunków koperty. |
| abandoned.<id>.json | Zapisany wynik żądania, którego klient nie doczekał. |

Wysyłaj jedno żądanie naraz. Plugin sprawdza identyfikator żądania przed użyciem go w nazwie pliku anulowania. Żądania większe niż 64 KiB są odrzucane. Plugin publikuje odpowiedzi przez atomową podmianę pliku tymczasowego. Zadanie uznaje za zakończone dopiero po opublikowaniu odpowiedzi i usunięciu żądania. Do tego czasu ponawia tylko te dwie czynności, a komendy nie wykonuje drugi raz, także wtedy, gdy przejściowo nie może odczytać `request.json`. Cudzego żądania nie usuwa.

`client.lock` koordynuje wyłącznie równoległe uruchomienia dołączonego klienta PowerShell. Klient usuwa plik tylko wtedy, gdy sam go utworzył i nadal zawiera on jego identyfikator. Plugin ani zewnętrzni klienci protokołu nie używają tej blokady, więc powinni samodzielnie serializować żądania. Jeśli klient zakończy się awaryjnie, następny klient sam odzyskuje jego blokadę według zasad opisanych niżej. Przed ręcznym usunięciem pliku upewnij się, że żaden klient DevBridge nie działa.

#### Niepotwierdzone żądania

Gotowa odpowiedź może stać się widoczna z kilkusekundowym opóźnieniem. Dlatego klient czeka na nią do dziesięciu sekund po anulowaniu, a następny klient odzyskuje blokadę zakończonego procesu dopiero dziesięć sekund po terminie żądania. Obie wartości pochodzą z `DevBridgeResponseGraceSeconds` w `client/powershell/DevBridge.IpcPolicy.ps1`.

Jeśli odpowiedź na komendę zmieniającą stan nie nadejdzie, klient tworzy plik `unconfirmed.<id>.json`. Nie wiadomo wtedy, czy gra wykonała komendę. Dopóki plik istnieje, dołączony klient nie wysyła kolejnych zmian stanu i nigdy sam nie ponawia poprzedniej. Nadal działają odczyty, `screenshot` oraz komendy zatrzymujące: `combat_cancel`, `camera_restore`, `events_stop` i akcja `stop` w `monitor` i `script_trace`.

Blokadę zmian znosi jedno z dwóch zdarzeń:

1. **Nadejdzie spóźniona odpowiedź z tym samym `id`.** Klient dopasowuje ją do właściwego żądania, także w trakcie obsługi następnego.
2. **Potwierdzisz sprawdzenie stanu.** Odczytaj stan gry, a potem dodaj do następnego wywołania `-AcknowledgeUnconfirmed <id>`.

Jeśli stan jest zły, przywróć zapis. `-RecoverUnconfirmed <id>` dopuszcza wtedy wyłącznie `menu_open`, `menu_select`, `menu_back` i `save_load`, a blokada pozostaje. Podaj wszystkie niepotwierdzone identyfikatory. Po sprawdzeniu wczytanego świata zakończ odzyskiwanie odczytem z `-AcknowledgeUnconfirmed <id> -BaselineRestored`. Zestaw testów z `-ConfirmBaselineRestore` wykonuje te kroki sam i znosi blokadę dopiero po sprawdzeniu slotu, świata i odcisku bazy.

Odpowiedź potwierdza wynik tylko wtedy, gdy zgadzają się `id` i `command`, `protocol_version` ma wartość 1, a `ok` jest wartością logiczną. W innym przypadku klient traktuje wynik jako niepotwierdzony.

Wynik trafia do `abandoned.<id>.json` w polu `outcome`: `response_received`, `unconfirmed`, `late_response_received` `acknowledged` albo `baseline_restored`. Oczekujący `request.json` nigdy nie jest usuwany ani zastępowany.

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

Dołączony klient po osiągnięciu własnego limitu czasu zapisuje znacznik tylko wtedy, gdy `request.json` nadal zawiera jego `id`, a następnie czeka do dziesięciu sekund na odpowiedź. Nie usuwa aktywnego żądania. Jeśli nie otrzyma potwierdzenia w tym czasie, kończy pracę z błędem i pozostawia stan plików do sprawdzenia. Dalsze kroki opisują [niepotwierdzone żądania](#niepotwierdzone-żądania).

## Koperta odpowiedzi i błędy

Każda odpowiedź zawiera `id`, `command`, `protocol_version`, `plugin_version` i `ok`. Odpowiedź błędu zawiera również:

    {
      "ok": false,
      "error_code": "world_not_ready",
      "error": "no world is currently loaded"
    }

Starsze pole tekstowe `error` jest zachowane. Klient powinien podejmować decyzje na podstawie `error_code`. Od wersji 1.0.0 ma je każda odpowiedź z `ok:false`. Gdy silnik odmówił albo nie potwierdził operacji i brak dokładniejszego kodu, `error_code` powstaje ze statusu: `operation_rejected`, `operation_failed` lub `operation_unconfirmed`.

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
| parser_unavailable | Parser Daedalusa jest niedostępny. Dla `script_trace` także wtedy, gdy kod interpretera w grze różni się od obsługiwanej wersji; śledzenie nie zmienia wtedy niczego. |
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

Błędy dostępu do katalogu lub plików (`exchange_directory_unavailable`, `request_file_unavailable`) oraz błędy publikacji odpowiedzi (`response_write_failed`, `response_request_mismatch`) również mogą oznaczać brak nowej odpowiedzi. Przy błędzie publikacji plugin ponawia zapis, jeśli nadal obsługuje to samo żądanie. Zawsze sprawdzaj zgodność `id` w `response.json` i w razie problemu analizuj `diagnostics.jsonl`; znajdujący się tam wcześniejszy plik odpowiedzi nie jest potwierdzeniem bieżącego żądania.

### Kody diagnostyczne w `diagnostics.jsonl`

Każdy kod błędu zwrócony w `error_code` jest również zapisywany diagnostycznie. Poniższe kody dotyczą warstwy plików, hooka lub heartbeat i same w sobie nie są odpowiedzią protokołu:

| Kod diagnostyczny | Znaczenie |
| --- | --- |
| exchange_directory_unavailable | Plugin nie może utworzyć ani uzyskać dostępu do katalogu wymiany. |
| request_file_unavailable | Nie można sprawdzić lub odczytać pliku żądania, na przykład gdy trzyma go inny program. Plugin nie usuwa takiego żądania i ponawia próbę. |
| request_too_large | Żądanie przekracza 64 KiB; plik jest usuwany bez odpowiedzi. |
| malformed_request | JSON lub koperta bez poprawnych tekstowych pól `id` i `command` są nieprawidłowe; plik jest odrzucany bez odpowiedzi. |
| invalid_request_identity | `id` nie spełnia wzorca albo `command` jest puste, dłuższe niż 64 bajty UTF-8 lub zawiera NUL; plik jest odrzucany bez odpowiedzi. |
| protocol_version_unsupported | Nieobsługiwana wersja protokołu; poza wpisem diagnostycznym klient otrzymuje odpowiedź z `error_code`. |
| response_write_failed | Publikacja odpowiedzi nie powiodła się; plugin ponawia zapis dla aktywnego żądania. |
| response_request_mismatch | `request.json` nie zawiera już obsługiwanego `id`; plugin nie publikuje nieaktualnej odpowiedzi. |
| heartbeat_write_failed | Nie udało się zapisać tymczasowego pliku heartbeat. |
| heartbeat_publish_failed | Nie udało się opublikować pliku heartbeat. |
| heartbeat_error | Nieoczekiwany wyjątek podczas tworzenia heartbeat. |
| player_ai_hook_error, npc_damage_hook_error, parade_hook_error | Błąd obserwacji w hooku silnika. Gra działa dalej, a aktywne sterowanie kończy się powodem `controller_error`. |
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

Plugin zapamiętuje ostatnią wysłaną parę nazwy i identyfikatora scenariusza w bieżącym świecie. Ponowne wysłanie tej samej pary zwraca `ok: true` oraz `already_dispatched: true`, ale nie zapisuje jej ponownie do symbolu kolejki — nawet jeśli mod zdążył już wyzerować ten symbol. Ponowienie będzie możliwe po skutecznym wysłaniu innego scenariusza, po zmianie świata albo po wczytaniu zapisu, także tego samego świata. Ten mechanizm chroni przed przypadkowym powtórzeniem, ale oznacza, że ponowne uruchomienie tego samego scenariusza w tym samym świecie wymaga zaplanowanego resetu poprzez inny scenariusz lub zmianę świata.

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

`life.immortal` odczytuje flagę nieśmiertelności, a `life.flags` surowe flagi NPC. `combat_profile` zawiera siłę, zręczność, identyfikator taktyki silnika i wartości `hit_chance`. Brak flagi nie gwarantuje, że obrażenia zostaną zadane w każdej sytuacji.

Zamiast `name` można przekazać `vob_id` z bieżącego `npc_search`. Gdy oba pola są obecne, pierwszeństwo ma `name`, zgodnie z zachowaniem v0.4.5.

Obiekt `perception` zawiera surowe pola `active_raw`, `active_time_raw` i `active_delta_raw` z `oCNpc` oraz `registered_callbacks`: listę identyfikatorów `NPC_PERC_*`, dla których `HasPerception` zwraca prawdę, wraz z surowym `function_id` z `GetPerceptionFunc`. `registered_count` podaje liczbę takich wpisów. `player_state` zwraca ten sam obiekt dla bohatera. Są to pola i rejestr callbacków silnika, nie historia zdarzeń percepcji, lista ostatnio zauważonych obiektów ani dowód wywołania funkcji skryptowej.

W obiekcie `dialogue` pole `active` oznacza udział NPC w aktywnym menedżerze dialogów albo w widocznym widoku rozmowy. `participant_link_active` osobno pokazuje, czy `talkOther` wskazuje inną postać; samo takie powiązanie nie dowodzi trwającej rozmowy. `manager_active` i `conversation_view_visible` ujawniają źródła potwierdzenia.

### Stan bohatera i diagnostyka kolizji

player_state nie wymaga dodatkowych pól. Opcjonalne `include_ledge_probe:true` dodaje `ledge_probe` z polami `available`, `can_jump_ledge`, `climb_range` i `jump_range`. Odczyt wywołuje sprawdzenie silnika dla bieżącej pozycji i orientacji. Wynik nie potwierdza wejścia na krawędź. Do potwierdzenia porównaj pozycję, stan ciała i podłoże po ruchu. Zwraca te same grupy informacji o bohaterze co npc_inspect, flagę player, dostępne parametry oCAIPlayer (ruch, prędkość, wysokość stóp i głowy, kontakt z podłożem, spadanie i poślizg), collision_support oraz pomocniczy ground_probe.

player_collision nie wymaga dodatkowych pól. Zwraca odczyt character_support, cztery raycasty przeszkód: przód i tył po 180 jednostek, lewo i prawo po 140 jednostek, oraz dostępny stan ruchu i kolizji. W odpowiedzi full_character_simulation ma wartość false: są to odczyty silnika i sondy, a nie pełna symulacja kolizji ani dowód, że postać może przejść daną trasą.

### WayNet

    {"command":"waypoint_search","name_contains":"WP","limit":64,"offset":0}

waypoint_search przyjmuje name_contains i/lub dokładne name; limit ma zakres 1–256, offset 0–100000. waypoint_inspect wymaga dokładnego name. Obie odpowiedzi opisują pozycję waypointa i jego dostępne połączenia.

    {"command":"waynet_nearest","position":[0,0,0]}

Alternatywnie waynet_nearest przyjmuje nazwę VOba w polu vob. waynet_local_graph wymaga center (nazwy waypointa), a opcjonalnie przyjmuje depth 0–8 (domyślnie 2) i max_nodes 1–256 (domyślnie 64). waynet_check przyjmuje component_scan_limit 1–100000 (domyślnie 100000); raportuje liczbę punktów i krawędzi, odizolowane punkty, krawędzie bez celu oraz próbkę słabo spójnych składowych. Listy próbek są ograniczone.

    {"command":"waynet_route","start":"WP_START","target":"WP_END","max_nodes":20000}

waynet_route wykonuje ograniczony algorytm Dijkstry po krawędziach WayNetu. Używa dodatniego kosztu krawędzi, a gdy go brak, odległości euklidesowej między punktami. max_nodes ma zakres 1–100000. Odpowiedź jawnie zwraca algorithm i physical_walkability_verified:false. Trasa grafowa nie jest wynikiem nawigacji AI ani gwarancją przejścia w świecie.

### Odczyt Daedalusa i inspekcja movera

daedalus_read może odczytywać także stałe. Zmienne klasowe zwracają wyłącznie metadane z value_available:false, ponieważ klasa wymaga aktywnego kontekstu instancji. Odczyt tablic obejmuje tylko zakres wskazany przez start_index i count.

    {"command":"daedalus_search","name_contains":"TEST","limit":64,"offset":0,"scan_limit":20000}

daedalus_search zwraca metadane symboli; limit 1–256, offset 0–100000, scan_limit 1–100000, filtr do 128 znaków. Skan jest ograniczony do 15 ms. daedalus_read wymaga symbol i opcjonalnie przyjmuje start_index 0–4095 oraz count 1–256. Odczyt obejmuje int, float i string, również tablice w żądanym zakresie. Ciągi są obcinane po 4096 bajtach. Typy nieobsługiwane oraz zmienne klasowe otrzymują value_available:false i value_reason. Plugin nie zapisuje dowolnych symboli Daedalusa.

W `daedalus_search` opcjonalne `start_index` wybiera początek skanu tablicy. Odpowiedź zawiera `total_symbols` i `next_index`; gdy skan jest niepełny, kolejne żądanie może użyć `next_index` jako `start_index`. `offset` pomija dopasowania w obrębie danego skanu.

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
| input_unavailable | System wejścia gry nie jest dostępny dla sterowania bohaterem albo silnik nie przyjmuje wysyłanego ruchu. Najczęstsza przyczyna: okno gry nie jest na pierwszym planie. |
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

`game_state` działa bez aktywnego świata, jeśli hook menu lub renderera jest dostępny. Zwraca `world_ready`, `world_name`, stany gry, menu, dialogu, sceny, ekwipunku, zapisu/odczytu, zmiany świata, śmierci i blokady wejścia. Każdy stan ma oznaczenie `confirmed`, `likely`, `unknown` lub `unavailable`; pola `control_blockers` wyjaśniają, dlaczego zwykłe sterowanie może być niedostępne. Brak aktywnego dialogu sam w sobie nie potwierdza dostępności sterowania. Pole `window_active` informuje, czy okno gry jest na pierwszym planie. Silnik przyjmuje ruch tylko z aktywnego okna, dlatego `player_move`, `player_walk_to` i `player_navigate` kończą się po około sekundzie wynikiem `input_unavailable`, gdy okno jest nieaktywne. Odczyty działają bez zmian. Pole `keyboard_focus` mówi, czy okno gry ma fokus klawiatury. Bez niego silnik odrzuca sterowanie, nawet gdy na pierwszym planie jest inne okno tego samego procesu, na przykład ekran startowy Union. Komendy ruchu przywracają wtedy okno gry i fokus same i dodają do odpowiedzi `keyboard_focus_restored`. Nigdy nie zasłaniają okna innego programu. Odpowiedź z `input_unavailable` zawiera `input_diagnostics` ze stanem okna, fokusu i przypisanych klawiszy.

`menu_state` opisuje aktywne menu i zaznaczoną pozycję. `menu_list` zwraca stronę pozycji z wewnętrznymi identyfikatorami, widocznym tekstem, typem i akcją, dostępnością, widocznością i stanem zaznaczenia. `offset` ma zakres 0–150, a `limit` 1–100. Identyfikatory silnika nie zależą od języka interfejsu; tekst wyświetlany może być niemiecki lub polski.

Wymagana jest konfiguracja `allow_menu_control:true`. Najpierw odczytaj listę, następnie wybierz element przez `menu_select`, a do aktywacji użyj `menu_open` z `confirm_item_id` równym stabilnemu ID zaznaczonej pozycji. Działania rozpoznane po ID jako nowa gra, wyjście, usunięcie lub zapis wymagają dodatkowo `confirm_destructive:true`; pozycja wczytywania nie jest traktowana jak zapis/nadpisanie. `menu_back` wysyła Escape przez obsługę silnika tylko wtedy, gdy aktywne jest menu; bez menu zwraca `menu_unavailable` i nie otwiera pauzy z poziomu rozgrywki. Odpowiedź aktywacji potwierdza przyjęcie przez silnik, a nie końcowy rezultat; stan menu odczytaj ponownie.

    {"command":"menu_select","menu_id":"<menu_id>","item_id":"<item_id>"}
    {"command":"menu_open","confirm_item_id":"<selected_item_id>"}
    {"command":"menu_open","confirm_item_id":"<destructive_item_id>","confirm_destructive":true}

Pozycja MENUITEM_LEAVE_GAME_YES w oknie wyjścia również wymaga dodatkowego potwierdzenia.

### Zapisy gry

`save_list` zwraca strony slotów aktywnego moda (`offset` 0–100, `limit` 1–100), a `save_inspect` odczytuje metadane jednego slotu (slot 0–99). Dostępność zależy od inicjalizacji menedżera zapisów silnika; plugin nie zakłada wspólnej ścieżki `saves` dla różnych profili.

Wymagana jest konfiguracja `allow_save_operations:true`. `save_create` używa mechanizmu zapisu silnika i zapisuje wyłącznie w slocie menedżera bieżącego moda. Zajęty slot wymaga jednocześnie `overwrite:true` i `confirm_overwrite_slot` równemu jego numerowi. `save_load` wymaga `confirm_load_slot` równego `slot`, otwartego menu wczytywania zapisów silnika oraz istniejącego, zgodnego zapisu. Wskazany slot musi mieć widoczny i wybieralny wiersz; plugin wybiera go i aktywuje standardową obsługą menu silnika. Gdy menu wczytywania nie jest aktywne, najpierw otwórz je przez `menu_select` i `menu_open`. Odpowiedzi `save_create` i `save_load` zawierają główne pole `ok`: ma ono wartość `true` dla statusów `running`, `loading` i `completed`, a `false` dla statusów `failed` i `unconfirmed`. Anulowanie żądania nie przerywa trwającego zapisu na dysk. `operation_id` pozwala powtórnie odczytać wynik tej samej operacji bez jej powtarzania; `save_status` udostępnia ostatni status. Użycie tego samego `operation_id` dla innego rodzaju operacji, slotu, nazwy lub zgody na nadpisanie zwraca `operation_id_conflict` i niczego nie zmienia. Plugin pamięta 64 ostatnie operacje do zamknięcia gry. Stan `loading` ani samo zaobserwowanie przejścia silnika nie są sukcesem: wynik jest potwierdzany dopiero, gdy ładowanie zakończy się aktywnym światem i zmianą kontekstu świata lub bohatera. Brak takiej zmiany po 120 sekundach zwraca `unconfirmed`; odpowiedź zawiera też `transition_observed`.

    {"command":"save_list","offset":0,"limit":100}
    {"command":"save_inspect","slot":1}
    {"command":"save_create","slot":2,"name":"DevBridge regression"}
    {"command":"save_create","slot":2,"overwrite":true,"confirm_overwrite_slot":2,"name":"DevBridge regression"}
    {"command":"save_load","slot":1,"confirm_load_slot":1,"operation_id":"load-test-001"}
    {"command":"save_status"}

### Dialogi i interakcje ze światem

Po zakończeniu nauki główne tematy NPC mogą być widoczne w `DlgChoice`, mimo że poprzedni `Info` nadal istnieje. `dialogue_select` zaznacza temat w widoku wyboru silnika i zatwierdza go tak jak klawisz Enter. Sprawdź późniejszy stan przez `game_state` lub `dialogue_choices`, ponieważ wynik może pojawić się w kolejnej klatce.

`dialogue_state` łączy stan menedżera rozmów z widokami dialogu silnika. Gdy `oCInformationManager::Info` nie udostępnia listy, `dialogue_choices` odczytuje bieżące pozycje z widoku `DlgChoice`; `dialogue_select` wymaga aktualnego `choice_id`, opcjonalnie także bieżącego `topic`, i odrzuca nieaktualne lub niedostępne pozycje jako `stale_dialogue_choice`. `dialogue_advance` działa tylko wtedy, gdy silnik nie oczekuje wyboru. Zleca jedną klatkę standardowego wejścia `GAME_ACTION` przez `oCAIHuman::DoAI` i od razu zwraca `status:"submitted"`, `operation_id` oraz `result_confirmed:false`. Zdarzenie `dialogue.advance_input_dispatched` potwierdza, że wejście przeszło przez klatkę AI i zostało zwolnione; samo w sobie nie dowodzi, że silnik przesunął dialog. `dialogue.advance_confirmed` potwierdza zmianę tekstu, tematu, stanu oczekiwania albo zakończenie sesji po tej klatce; `dialogue.advance_unconfirmed` opisuje brak wejścia, zmianę sesji/tematu/stanu przed wejściem, zmianę świata/gracza lub brak postępu silnika. Przed wysłaniem klatki kod ponownie sprawdza sesję, temat i stany oczekiwania oraz zapisuje aktualny tekst, a po niej przywraca poprzedni stan wejścia. Odpowiedź zachowuje pole `engine_handled` dla zgodności; przy tej asynchronicznej ścieżce ma ono wartość `false` i nie oznacza wyniku operacji. `dialogue_history` filtruje bufor do zdarzeń `dialogue.*`; tekst jest odczytywany z widoku rozmowy Gothica, porządkowany według położenia wierszy i dołączany do sesji z identyfikatorem `dialogue_id`. Nazwa mówiącego jest podawana tylko wtedy, gdy pierwszy wiersz odpowiada nazwie NPC znanej silnikowi; w przeciwnym razie pozostaje niedostępna. Wybrana odpowiedź gracza nie jest ponownie raportowana jako wypowiedź NPC.

`player_state` i `npc_inspect` rozróżniają aktywny dialog od samego powiązania `talkOther`. Pole `dialogue.active` jest potwierdzone, gdy postać uczestniczy w aktywnym menedżerze albo gdy widok rozmowy jest widoczny i istnieje powiązanie uczestników. `participant_link_active` zachowuje surową informację o takim powiązaniu.

`npc_interact` sprawdza zwykłe warunki dostępności NPC, ustawia go jako cel i przez hook `oCAIHuman::DoAI` podaje na jedną klatkę standardowe wejście `GAME_ACTION`. Nie wywołuje funkcji Daedalusa ani nie omija warunków fabularnych i stanu AI NPC. Odpowiedź `status:"submitted"` oznacza jedynie wysłanie wejścia; potwierdzenie pojawia się osobno dopiero po wykryciu aktywnej rozmowy z tym NPC. Wejście zostaje przywrócone po klatce AI. Polecenie wymaga jednocześnie `allow_dialogue_control:true` i `allow_world_interactions:true`.

`vob_focus`, `vob_interact` i `item_pickup` wymagają `vob_id` zwróconego przez bieżącą diagnostykę. Uchwyt traci ważność po zmianie świata, wczytaniu zapisu, usunięciu obiektu ze świata i ponownym uruchomieniu gry. Nigdy nie wskazuje potem innego obiektu. Nazwa VOba nie jest używana jako jedyny identyfikator. `vob_focus` ustawia cel tylko na chwilę: silnik wybiera cel sam na podstawie położenia i kierunku bohatera, więc kolejne żądanie zwykle widzi już inny obiekt mimo `result_confirmed:true`. Aby utrzymać cel, obróć bohatera w jego stronę przez `player_turn`. `vob_interact` wymaga obiektu pochodnego od `oCMobInter`, odległości do 300 jednostek oraz zgody `CanInteractWith` silnika. Następnie ustawia cel i przez hook `oCAIHuman::DoAI` podaje standardowe wejście `GAME_ACTION` przez jedną klatkę AI, po czym przywraca poprzedni stan wejścia. Nie wysyła bezpośrednio `EV_USEMOB`, nie wywołuje funkcji skryptowych i nie wymusza stanu obiektu. Odmowa `CanInteractWith` zwraca `interaction_unavailable` przed wysłaniem wejścia. Odpowiedź `status:"submitted"` oznacza tylko próbę; późniejsze `world.vob_interaction_confirmed` albo `world.vob_interaction_unconfirmed` opisuje wynik obserwowany w silniku. Potwierdzenie może wynikać ze zmiany stanu obiektu, powiązania gracza z obiektem albo stanu ciała gracza. Brak potwierdzenia po 3 sekundach oznacza, że silnik nie rozpoczął wykrywalnej interakcji. `item_pickup` także korzysta ze zwykłej ścieżki silnika, a efekt należy potwierdzić przez `inventory_list`.

Na lokalnym kandydacie x86 Release `94670B13` (SHA-256 `94670B13884712DE48718CE633231F6394C34FE316996F32F3FAF17692645C49`) sekwencja slotu testowego 10 potwierdziła cykl: `item_drop` zmniejszył odczytaną liczbę sztyletów 1→0, `vob_search` znalazł upuszczony `oCItem` `ITMW_1H_VLK_DAGGER` 107,272 jednostki od gracza, a `item_pickup` i odczyt końcowy przywróciły liczbę 0→1. Sekwencja PASS 5/5; nie zapisano gry. Wyszukiwanie zwróciło właściwy przedmiot, lecz zakończyło się limitem czasu po 17 728 węzłach (`scan_time_limited:true`, `scan_truncated:true`), więc nie potwierdza pełnego skanu świata. Kandydat jest lokalny i nieopublikowany.

W testach wydania v0.3.0 rzeczywistą interakcję z łóżkiem potwierdzono przez zmianę stanu ciała gracza i powiązanie z obiektem, mimo że liczbowy stan łóżka pozostał bez zmian. Widok wyboru pory snu został udostępniony przez API dialogów jako widok związany z `PC_HERO`; obecna diagnostyka nie odróżnia jeszcze takiego menu obiektu od rozmowy z NPC.

`inventory_list` zwraca stronicowany odczyt przedmiotów (`offset` 0–100000, `limit` 1–100). `inventory_use` wskazuje `instance_id`, a opcjonalnie `name_id`, by ograniczyć ryzyko użycia niewłaściwego przedmiotu. Wymaga `allow_world_interactions:true`; wynik silnika jest raportowany jako przyjęty lub odrzucony, ale efekt należy potwierdzić ponownym odczytem. Mikstury, żywność i dokumenty plugin używa tak jak ekwipunek gry: bohater odtwarza animację, a przedmiot znika po jej zakończeniu. Pole `source` podaje użytą ścieżkę silnika, a `reason` powód odmowy, na przykład `item_interaction_active`, gdy bohater jeszcze używa poprzedniego przedmiotu. `journal_read` stronicuje rzeczywiście zapisane wpisy (`offset` 0–100000, `limit` 1–64; do 512 tematów i 128 pozycji na temat) i obsługuje `section:"all"`, `"missions"` lub `"notes"`.

    {"command":"dialogue_choices"}
    {"command":"dialogue_select","choice_id":"<choice_id>","topic":"<topic>"}
    {"command":"npc_interact","vob_id":"<vob_id>"}
    {"command":"item_pickup","vob_id":"<vob_id>"}
    {"command":"inventory_list","offset":0,"limit":100}
    {"command":"inventory_use","instance_id":1001,"name_id":"ITFO_POTION"}
    {"command":"journal_read","section":"missions","offset":0,"limit":25}

### Zdarzenia runtime

`events_start` rozpoczyna rejestrowanie w pamięci, `events_read` zwraca do 128 zdarzeń po nieujemnym `after_id` (opcjonalnie z dokładnym filtrem `type` do 64 znaków), a `events_stop` kończy rejestrowanie. Bufor przechowuje najwyżej 256 wpisów; odpowiedź zawiera zakres ID i `overflow`, jeśli starsze wpisy wypadły. Zdarzenie zawiera `event_id`, `time_unix_ms`, `type`, dostępny kontekst świata oraz szczegóły. Obecna implementacja rejestruje obserwowane zmiany świata, gracza, zdrowia i śmierci gracza, pauzy, menu, dialogu, operacji zapisu/odczytu, a także wysłane przez API próby interakcji. Dla interakcji VObów wynik jest rejestrowany jako `world.vob_interaction_confirmed` albo `world.vob_interaction_unconfirmed`; samo zdarzenie `submitted` nie potwierdza działania silnika. Wpisy `world.npc_observed`, `world.mob_observed`, `world.mover_observed` i `world.trigger_observed` są emitowane jako `result_observation` po udanym wywołaniu odpowiedniej komendy inspekcji podczas rejestrowania. Zawierają odczytany snapshot, a nie ciągły strumień zmian. Kolejne próbki `npc_inspect` tego samego NPC mogą dodatkowo wyemitować `world.npc_state_transition`, gdy zmieni się obserwowany podpis stanu życia, akcji, podstanu, rutyny, fazy, pozycji celu AI, tożsamości celu NPC/przedmiotu, waypointu, wroga/fokusu lub aktywnej percepcji. To porównanie jawnych odczytów, więc krótkie stany pomiędzy nimi mogą zostać pominięte. Nie są automatycznie wykrywane wszystkie aktywacje triggerów i moverów, śmierć i obrażenia wszystkich NPC ani wpisy dziennika. Rejestracja nie zapisuje danych na dysk.

`events_start` opcjonalnie przyjmuje `combat_trace:true`, aby rejestrować ręcznie sterowaną walkę gracza jako `combat.human_trace`; odpowiedź `events_start` i `events_read` zawiera `combat_trace_enabled`. Hook `oCAIHuman::DoAI` próbuje odczytać dziewięć zmapowanych stanów wejść `zCInput` (`GAME_ACTION`, kierunki, strafe, `GAME_PARADE` i `GAME_SLOW`) przed wykonaniem AI silnika; wpis powstaje przy zmianie wejścia lub obserwowanego stanu, a w pozostałych przypadkach co najwyżej co 100 ms. Szczegóły zawierają pozycje, dystans, HP, fight move, obronę, tryb broni i body state gracza oraz wybranego wroga. `player_can_parade_target` i `player_can_parade_target_raw` zapisują migawkowy wynik `oCAniCtrl_Human::CanParade` dla wybranego celu; null oznacza brak kontrolera animacji albo martwy/nieprzytomny cel. To wyłącznie ocena możliwości raportowana przez silnik w chwili próbki, nie dowód skutecznej obrony przed konkretnym ciosem; kandydat DLL zawierający te pola został zbudowany, ale ich zapis nie został jeszcze potwierdzony runtime. `target_selection` określa, czy cel pochodzi z `player_enemy`, czy z `focus_vob`, i zapisuje relację `enemy` w obu kierunkach oraz wynik `IsHostile`; pozwala to odróżnić cel wyłącznie skupiony od wskazanego przez silnik wroga, ale samo nie rozstrzyga, czy zachowanie NPC było agresywne. Runtime potwierdził obecność tych pól, a zarazem ujawnił, że martwy cel może pozostać fokusem. Aktualny kod zapisuje próbkę przejścia do śmierci, a następnie pomija kolejne próbki tego samego martwego celu; zmiana celu wznawia zapis. Rejestrator pomija klatki z aktywnym żądaniem sterującym DevBridge, działa tylko podczas jawnego rejestrowania, korzysta z ograniczonego bufora zdarzeń i nie zapisuje plików. Odczyt dotyczy logicznych stanów akcji silnika, nie fizycznych klawiszy ani surowego wejścia urządzenia; krótkie stany pomiędzy wywołaniami AI mogą zostać pominięte. Błąd tworzenia wpisu wyłącza tylko śledzenie walki; `combat_trace_enabled` pokazuje aktualny stan. Dla dłuższego pojedynku ustaw `capacity` na 2048 i po walce odczytaj zdarzenia filtrem `type:"combat.human_trace"`.

Próbki śladu zawierają także `forward_world` (wektor kierunku), surowy `fight_range` z silnika dla obu postaci oraz wynik `player_can_parade_target`. Interpretacja `fight_range` jako rzeczywistego zasięgu trafienia i znaczenie `CanParade` dla konkretnego ciosu wymagają weryfikacji runtime.

Eksperymentalny klient `client/powershell/Record-HumanCombat.ps1` uruchamia rejestrację, okresowo zapisuje wszystkie zdarzenia do nowego pliku JSONL i kończy ją po Enter w swoim oknie. Wymaga `-GameRoot` i `-OutputPath`; ostrzega o przepełnieniu. Poprzedni kandydat `73A64CE2` przeszedł krótki test runtime rejestracji i filtrowania martwego celu. Nowe pola `player_can_parade_target` są obecne w zbudowanym kandydacie, ale wymagają jeszcze sprawdzenia w grze.

Każda próbka zawiera również aktywne kanały animacji obu modeli: nazwę, numer klatki, liczbę klatek i stan zanikania. Dane są eksperymentalne i wymagają weryfikacji w grze; klatka animacji nie jest automatycznie rozpoznaną fazą ataku.

Podczas włączonego śladu wszystkie zdarzenia bufora zawierają `qpc_ticks` i `qpc_frequency` zegara QueryPerformanceCounter, co umożliwia porównywanie odstępów między wejściem, obserwacją i obrażeniami w ramach jednego uruchomienia gry. Zera oznaczają niedostępny pomiar.

Pole `details.input_qpc_ticks` oznacza chwilę zakończenia odczytu zmapowanych wejść przed wywołaniem AI; `qpc_ticks` zdarzenia jest pobierany po AI. Oba używają `qpc_frequency` i nie wskazują dokładnego czasu fizycznego naciśnięcia klawisza.

Podsumowanie klienta zawiera `combat_trace_samples`; zero oznacza, że nie zapisano żadnych próbek walki i sesja nie nadaje się do analizy tych próbek.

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

Wydana DLL x86 Release `897E0102` ma SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`. Zachowuje 57 komend v0.3.0 i dodaje 22 poniższe, łącznie 79 nazw; protokół pozostaje w wersji 1. Macierz testbedu odnotowuje runtime dla 51 komend. Routing mock 79/79 jest oddzielnym dowodem automatycznym i nie oznacza pełnego runtime wszystkich poleceń. Szczegóły oraz ograniczenia przypisane do buildów znajdują się w [raporcie testbedu](archive/testbed/TESTBED-STATUS.md).

### Walka i obrażenia
Nowsze próby v0.4.5 rozszerzają adaptive o ograniczone wykrywanie celów grupowych: podczas aktywnego kontrolera hook AI rejestruje w puli do 16 wrogich NPC, które silnik aktualizuje w odległości do 1800 jednostek. Dodatkowe cele są filtrowane po życiu i wrogości; sama rejestracja nie oznacza, że NPC już atakuje. Po zmianie celu kontroler resetuje detektor zakleszczenia. Gdy podejście traci postęp, może raz na każdy poziom eskalacji wykonać 12 klatek wejścia do przodu z ruchem bocznym. To eksperymentalna korekta kierunku, nie pathfinding ani gwarancja przejścia wokół przeszkody.

Na lokalnej DLL x86 r10 (`6E3C2E8B29EEA18FAEC8E98003AEE1D7F6CCE186E2CF96D124CF65EDC2DA62BD`) test grupowy w slocie 10 pokonał pierwszego Goblina i przełączył cel na drugiego. Bohater ruszył w jego stronę, a zarejestrowana odległość zmalała z około 1127 do 740 jednostek, lecz nie zadał temu celowi obrażeń i kontroler zakończył się `no_progress`. Próba bez jawnej listy dodatkowych celów również automatycznie wykryła jednego Goblina w zasięgu 1800, pokonała pierwszego, po czym utknęła na kolejnym. W obu próbach bohater zachował HP, sterowanie zwolniono, ping zadziałał, a zapis pozostał bez zmian. To potwierdza wykrywanie i pojedynczą zmianę celu oraz fizyczny ruch w kierunku drugiego przeciwnika, ale nie ukończenie walki wieloosobowej. Testowana scena zawierała więcej Goblinów, dlatego nie była izolowanym pojedynkiem 1v1.

Historyczny lokalny kandydat x86 Release `94670B13` (SHA-256 `94670B13884712DE48718CE633231F6394C34FE316996F32F3FAF17692645C49`) skompilował się; mock protokołu zaliczył 8/8 grup i routing 79 komend, a walidacja runnera sekwencji 13/13. W dodatkowym, skróconym czasowo runtime w slocie 10 bohater miał 40/40 HP, gdy akcja się rozpoczęła. Goblin w ruchu 12 został wykryty w odległości 70,258; wejście przetworzono przez 3 klatki AI, postać przemieściła się o 10,501 jednostki, po czym 32 ms od `input_processed_at` Goblin zadał 5 HP (40→35, ruch 13). Wejście zwolniono, ale unik nie został potwierdzony. Wcześniejsza próba tego SHA wykonała 32 klatki i przemieściła postać o 126,301 jednostki, lecz przed wysłaniem żądania bohater miał już 35/40 HP. Oba wyniki potwierdzają przetworzenie sterowania/ruch; nie dowodzą uniknięcia konkretnego ciosu. Kandydat pozostaje lokalny i nieopublikowany.

W runtime przeprowadzonym na buildzie x86 Release `7E2C5324` (SHA-256 `7E2C5324274F7C60C6A7CE814CAA9CB78724BC591F13DAD88AD8ECDA33422981`) kontroler ukończył runtime w Gothicu po pokonaniu Goblina: 4 potwierdzone trafienia po 5 HP w 5 próbach, 20→0 HP; jedno wejście nie trafiło. Bohater zachował 40/40 HP. Kontroler wykonał 1 próbę bloku i 3 wiadomości `EV_PARADE`, odnotował jedną obserwację obrony, zakończył się `target_dead` po 11,063 ms, ustawił `input_released:true`, a kolejny `ping` zadziałał. `combat.block_observed` podało `guard_release_reason:"target_attack_recovered"`. Test potwierdza samodzielne pokonanie tego przeciwnika, ale nie skuteczną obronę: `combat.parry_effect` nie wystąpiło i nie było obrażeń gracza do sklasyfikowania jako zablokowane. Testbed przywrócono do bazowych DLL/config, 60 zapisów pozostało bez zmian, procesów testbedu nie było.

Na poprzednim buildzie x86 Release B2EB22D5 (SHA-256 `B2EB22D537FEFA83FE23BFFB1EC5C65882AAD8DE5EA1F8C01B9BCCCF3ABBAD10`) runtime na własnym slocie 10 zadał Goblinowi 5 HP (20→15) jednym trafieniem. Kontroler wykonał 1 próbę ataku i 2 próby bloku, wysłał 15 wiadomości `EV_PARADE`, odnotował 2 obserwacje obrony, 632 klatki ataku przy obronie (372 w zasięgu) i zakończył się z `max_attack_attempts`, `input_released:true`; HP gracza w wyniku kontrolera wynosiło 40/40. Późniejszy cios Goblina (40→35 HP) rozstrzygnął się 573 ms po zakończeniu kontrolera przy `victim_defending_before_damage:false` i `victim_can_parade_attacker_before_damage:false`. Hook `combat.parry_effect` nie zarejestrował wywołania. Ten test potwierdza normalne trafienie gracza i działanie guarda/orientacji, ale nie potwierdza redukcji obrażeń ani udanego parowania.

Przed każdą wiadomością `oCMsgAttack::EV_PARADE` komenda `combat_block` i kontroler `combat_engage` obracają bohatera w stronę aktualnego celu. Zdarzenie `combat.block_message_submitted` kontrolera zapisuje przed wysłaniem `player_fight_move_before_message`, `player_can_parade_attacker_before_message` oraz `player_facing_dot_to_target_before_message`. Wartości te opisują warunki przekazane silnikowi, a nie potwierdzenie obrony.

W trybie `combat_block(wait_for_attack:true)` plugin czeka bez utrzymywania wejścia, aż hook AI wskazanego NPC rozpozna rozpoczęcie ataku skierowanego na bohatera. Hook celu jedynie uzbraja obronę dla bieżącego cyklu; walidacja i wysłanie wiadomości odbywają się w hooku AI samego bohatera. Plugin obraca go w stronę napastnika, wysyła najwyżej jedną `EV_DEFEND` dla cyklu i utrzymuje zwykłe wejście `GAME_PARADE` tylko podczas tego cyklu. Sprawdza też bieżące `CanParade(target)` i wysyła najwyżej jedną `EV_PARADE` dla cyklu, wyłącznie przy dodatnim wyniku. Początkowa odpowiedź ma `input_released:true`, dopóki nie zostanie wykryty atak; wcześniejszy stan wejścia jest przywracany po zakończeniu cyklu, anulowaniu, utracie celu lub błędzie. Zdarzenia `combat.block_defend_message_submitted` i `combat.block_parade_message_submitted` rozdzielają obie próby; odpowiedź końcowa zawiera `defend_message_submitted`, `parade_message_submitted`, `defense_state_observed` i `player_can_parade_frames`. Wcześniejszy test w Gothicu potwierdził wejście w stan `isDefending` i dodatnie `CanParade` przez 27 klatek, ale bohater przyjął 39 HP (40→1); nie potwierdzono zablokowania ani parowania. To eksperymentalna metoda guarda, a nie potwierdzenie skuteczności: wymaga powiązania konkretnego ciosu z brakiem obrażeń albo innym potwierdzonym skutkiem obrony.

Zdarzenie `combat.block_animation_phase` próbkuje aktywne animacje celu i gracza nie częściej niż co 120 ms podczas oczekującej próby bloku. `combat.damage_resolved` dołącza animacje obu postaci dokładnie przy rozstrzygnięciu obrażeń. Są to dane do analizy timingu, nie dowód skutecznej obrony.

Hook `oCNpc::OnDamage` emituje `combat.damage_resolved` z pomiarem HP przed i po trafieniu, `actual_hp_loss`, silnikowymi wartościami `engine_damage_total`/`engine_damage_effective`, trybem obrażeń/broni, kierunkiem ofiary, atakującym i stanem walki. W hooku nie są odpytywane dodatkowe animacje, ochrona NPC ani tablice obrażeń według typu; `actual_hp_loss` pozostaje potwierdzonym wynikiem z rzeczywistej zmiany HP. Ograniczony rekord utrzymuje mały koszt ścieżki obrażeń i nie zmienia obliczeń gry.

Jeśli cel zakończy fazę ataku i rozpocznie następną podczas `combat_block(wait_for_attack:true)`, plugin ponownie uzbraja pojedynczą próbę `EV_DEFEND`/`EV_PARADE` dla nowego cyklu. Zdarzenie `combat.block_attack_cycle` i wynik `attack_cycles_observed` pokazują rozpoznane cykle. Limit timeoutu oraz zwalnianie wcześniejszego stanu `GAME_PARADE` pozostają bez zmian.

Po przetworzeniu klatki pole combat_state.last_action dla combat_dodge zawiera pozycję bohatera przed i po klatce, player_position_delta, movement_observed, player_damage_since_submission oraz effect_observation_status. Po zwolnieniu wejścia obserwacja pozostaje pending przez pełne 250 ms; `effect_confirmed:true` oznacza przemieszczenie większe niż 1 jednostka bez zdarzenia oCNpc::OnDamage gracza w tym oknie. Jeśli gracz otrzyma obrażenia podczas wejścia, wynik kończy się wcześniej z `effect_observation_reason:"player_damaged_during_input"`. Potwierdzenie oznacza ruch bez obrażeń w tym oknie, a nie samo w sobie uniknięcie konkretnego ataku; porównuj stan walki i kolejność zdarzeń obrażeń.

`combat_dodge` opcjonalnie przyjmuje `wait_for_attack:true`, `wait_for_attack_timeout_ms` (100–10000 ms, domyślnie 5000) oraz `direction` (`backward`, `strafe_left` lub `strafe_right`; domyślnie `backward`). W tym trybie plugin czeka w pętli gry na wrogi ruch ataku wskazanego NPC w zasięgu `max(GetFightRange(),100)+50`, a następnie tuż przed wejściem AI ponownie sprawdza ruch, wrogość i dystans. Po walidacji wejście ruchu jest podawane przez maksymalnie 12 klatek AI i przerywane, jeśli po jego rozpoczęciu pojawią się nowe obrażenia. Kierunki boczne używają wejścia cofania wraz z wejściem strafingu; nie wywołują natywnej animacji `StrafeLeft/Right` ani `CanStrafe`. Obrażenia otrzymane podczas oczekiwania nie anulują akcji: jeśli cel nadal wykonuje atak, wejście jest wysyłane, a wynik rozróżnia `player_damage_before_input` od `player_damage_after_input`. Jeśli wcześniejsze trafienie zakończyło już okno ataku, plugin aktualizuje punkt odniesienia i czeka na kolejne okno. Jeśli wskazany NPC zadał obrażenia, a jego faza ataku nadal trwa, plugin oznacza to okno jako rozstrzygnięte przed wejściem i nie wysyła spóźnionego uniku dla tego samego ciągu ataku; czeka, aż cel opuści ruchy ataku, zanim uzbroi reakcję na kolejne okno. Obrażenia od innych NPC nie są traktowane jako trafienie wskazanego celu. Początkowa odpowiedź ma `status:"waiting_for_target_attack"`; `combat_state.last_action` udostępnia identyfikator i status oczekiwania. Po limicie bez okna wynik podaje `input_not_processed` z powodem `attack_window_not_observed` albo `attack_window_missed_before_input`. Liczniki i ruchy okien odrzuconych przed wejściem są raportowane osobno. Parametr `direction` jest dostępny wyłącznie w trybie oczekiwania; bez `wait_for_attack` dotychczasowe natychmiastowe zachowanie pozostaje bez zmian. Po zwolnieniu wejścia wynik pozostaje `pending` przez pełne 250 ms; dopiero potem `effect_confirmed` może oznaczać, że postać się przemieściła i w tym oknie nie otrzymała obrażeń. `input_released_at_unix_ms` i `effect_observation_started_at_unix_ms` podają początek tego okna. Kandydat E993 x86 przetworzył w Gothic II 12 klatek i przemieścił bohatera o 32,74 jednostki, po czym zwolnił wejście. Bohater miał już 30/40 HP przed wejściem, pochodzące ze wcześniejszego podejścia; w 250 ms obserwacji po wejściu nie zarejestrowano dalszej utraty HP. To potwierdza wysłanie ruchu i zwolnienie sterowania, ale nie dowodzi uniknięcia konkretnego ciosu. Nawet potwierdzone przemieszczenie w oknie obserwacji nie dowodzi skuteczności uniku.

Na kandydacie `740B784928475C3CAC4C9CF78BBA2136B9B51E3A8346F60F133BA059B576531E` dwa testy z dobytą sztyletową bronią przeciw Goblinowi zaobserwowały `PREHIT` (ruch 12) tuż przed wejściem. Każdy przetworzył 12 klatek; bohater przesunął się o 126,83 i 129,00 jednostki, zachował 35/40 HP i nie otrzymał obrażeń przez pełne 250 ms po zwolnieniu sterowania. W obu próbach Goblin był następnie zaobserwowany w `RUN` (ruch 1), w odległości około 223 jednostek. To powtarzalna przesłanka, że cofnięcie z ruchem bocznym przerwało natarcie w tych dwóch sytuacjach, nie dowód dla innych przeciwników ani kątów ataku. Ruch boczny nadal jest wejściem `GAME_DOWN` + strafe, a nie natywną animacją uniku; test rozpoczął się po wcześniejszym otrzymaniu 5 HP obrażeń podczas podejścia.


`combat_dodge(wait_for_attack:true)` teraz sprawdza fazę wybranego NPC także w jego hooku AI przed aktualizacją przez silnik, a następnie korzysta ze zwykłego wejścia gracza. Na lokalnej DLL x86 `54CEE39606B4CEB5352232C74B5F2E6C9474486E581220EA6685F5AFB277C83C`, w rzeczywistym teście z dobytą bronią przeciw Goblinowi wykryto `PREHIT` (12) po 515 ms przy 152,72 jednostki; ruch przetworzył 12 klatek, bohater przesunął się o 128,92 jednostki, cel przeszedł do move 13 przy 224,84 jednostki, a w pełnym oknie 250 ms nie pojawiło się nowe obrażenie. Wejście zwolniono, ping działał, zapis pozostał niezmieniony. To potwierdza reakcję, ruch i brak obrażeń w jednej zaobserwowanej sekwencji; nie dowodzi skuteczności dla wszystkich ataków ani kąta, ani natywnej animacji uniku.

\n\nNa lokalnej DLL x86 `68D730A5293AFCDD061959D850BC614CE859C211E169C07A6C69A6C3D139A7F3` próba `combat_dodge(wait_for_attack)` przeciw wilkowi wykryła move 13 z dystansu 159,36 po 4,643 ms, przetworzyła 12 klatek cofania z ruchem bocznym i przesunęła bohatera o 123,97 jednostki. W pełnych 250 ms po wejściu nie odnotowano dalszych obrażeń; bohater pozostał przy 20 HP. Dwa wcześniejsze trafienia wilka po 10 HP znajdowały się już w historii przed wejściem, dlatego wynik potwierdza oczekiwanie, ruch i zwolnienie sterowania w tej sytuacji, ale nie dowodzi uniknięcia konkretnego ciosu. Oddzielny pełny test adaptive na tej DLL pokonał wilka (20→0) w 30,898 ms, 4/5 trafień, przy HP bohatera 30→30 podczas kontrolera po 10 HP straconych na podejściu; 13 decyzji uniku dało 5 wysłań, bez bloku ani parowania.\n\n`combat_state` jest odczytem bez parametrów albo przyjmuje opcjonalny `target_vob_id` z bieżącego `npc_search`. `can_attack_estimate` bierze pod uwagę życie celu, odległość względem `GetFightRange` i blokady sterowania; nie uwzględnia wszystkich warunków animacji, wyposażenia i kolizji, więc nie potwierdza wykonalności ani trafienia. `equipped_weapon` opisuje broń wyposażoną lub rozpoznaną w dłoni, a `hands.right` i `hands.left` podają aktualne VOby trzymane w dłoniach wraz z uchwytem `vob_id`. `weapon_mode_raw` pochodzi z `oCNpc::GetWeaponMode`; `animation_weapon_mode_raw` to osobna wartość z kontrolera animacji. `weapon_drawn_estimate` opiera się na trybie NPC: tryby 2–7 oznaczają dobyty sztylet, broń jednoręczną, dwuręczną, łuk, kuszę lub magię; 0 i 1 oznaczają brak dobytej broni, a nieznany tryb daje `null`.

Na lokalnej DLL x86 `1C9E27F3418C071A6D53CEAF263D18C8F22B90BA44DE7DF5B22453350A5C9108` rzeczywisty test `combat_dodge(wait_for_attack)` przeciw wilkowi odnotował dwa trafienia po 10 HP w ruchu 13, przy dystansach 267,6 i 199,3 — oba poza zasięgiem wejścia — i tylko jedno odrzucenie tego samego okna ataku. Akcja następnie wykryła ruch 12 po 1,911 ms, przetworzyła 12 klatek cofania z ruchem bocznym i przesunęła bohatera o 120,79 jednostki. W 250 ms po zwolnieniu wejścia nie zarejestrowano dalszych obrażeń, ale oba trafienia wystąpiły przed wejściem (40→20 HP). Wynik potwierdza obsługę trafienia poza zasięgiem, pojedyncze odrzucenie okna, ruch i zwolnienie sterowania; nie dowodzi uniknięcia konkretnego ciosu ani skuteczności bloku lub parowania.

`damage_history` przyjmuje `after_event_id` (liczba nieujemna, domyślnie 0) i `limit` 1–128 (domyślnie 64). Zwraca maksymalnie 128 ostatnich wpisów hooka `oCNpc::OnDamage`, w tym HP przed/po, faktyczną utratę HP, dostępnego sprawcę, tryby obrażeń, broń i stany życia. `attacker_distance_at_resolution` podaje dystans zarejestrowany w hooku między poszkodowanym a rozpoznanym NPC sprawcą; dla braku takiego NPC wartość wynosi `null`. `hp_loss_confirmed` oznacza dodatnią zmianę HP odczytaną po obsłużeniu obrażeń przez silnik. Pola `victim_defending_before_damage`, `victim_fight_move_before_damage` i `victim_can_parade_attacker_before_damage` są przechwytywane przed wywołaniem obsługi obrażeń silnika; ostatnie pole pochodzi z `oCAniCtrl_Human::CanParade` dla sprawcy zgłoszonego przez silnik i przyjmuje `null`, jeśli sprawca lub kontroler animacji są niedostępni. To diagnostyka stanu wejściowego, a nie dowód zablokowania ciosu. `victim_defending_at_resolution` pozostaje odczytem stanu po obsłudze obrażeń.

`weapon_draw` i `weapon_sheath` działają bez pól payloadu. Opcjonalny wybór `weapon_type` opisano w rozszerzeniach v0.5.0. Wysyłają do event managera gracza standardową wiadomość silnika `oCMsgWeapon::EV_DRAWWEAPON` albo `oCMsgWeapon::EV_REMOVEWEAPON`; nie wymuszają zmiany slotów bezpośrednio. Dobycie wymaga broni w slocie wyposażenia, a schowanie może wskazać broń rozpoznaną w dłoni. Odpowiedź potwierdza wysłanie wiadomości (`message_submitted:true`), a nie zakończenie animacji ani skutek; sprawdź ponownie `player_state` lub `combat_state`, w tym `inventory.hands` i `weapon_drawn_estimate`. Brak broni zwraca `weapon_unavailable`, a nieprawidłowy stan `weapon_action_unavailable`.

Pojedyncze `combat_attack`, `combat_block` i `combat_dodge` przyjmują opcjonalny `target_vob_id`, ale wskazany NPC musi już być aktywnym wrogiem albo celem gracza. Atak wręcz podaje `GAME_ACTION` z `GAME_UP` na jedną klatkę AI. Dla dobytego łuku lub kuszy wejście `GAME_ACTION` jest utrzymywane przez około 600 ms, po czym `GAME_UP` jest podawane przez trzy klatki AI. Trafienie wymaga potwierdzenia w `damage_history`. Blok wysyła do event managera gracza wiadomość `oCMsgAttack::EV_PARADE` i kolejkuje zwykłe wejście `GAME_PARADE` na cztery klatki AI; `combat_dodge` bez `wait_for_attack` wysyła jedną klatkę ruchu wstecz `GAME_DOWN` bez `GAME_ACTION`. Blok i unik mogą opcjonalnie przyjąć `wait_for_attack:true` oraz `wait_for_attack_timeout_ms` (100–10000 ms, domyślnie 5000). W tym trybie plugin czeka, aż wskazany NPC będzie wskazywał bohatera jako bieżącego przeciwnika (`enemy`) i znajdzie się w ruchu ataku. Nie wymaga to `IsHostile(player)`, jeśli silnik już kieruje aktywny atak na bohatera. Blok nie odrzuca takiego ataku na podstawie ogólnego szacunku zasięgu gracza; sprawdza okno w hooku AI atakującego, przed przejściem tej klatki silnika, i wysyła `EV_PARADE` dopiero wtedy, gdy bieżące `CanParade(target)` silnika zwróci wartość dodatnią. Utrzymuje zwykłe wejście `GAME_PARADE` do 480 klatek AI i rozpoczyna jednorazową próbę `EV_DEFEND` po przyjęciu żądania. Unik zachowuje limit zasięgu `max(GetFightRange(),100)+50`. To nadal eksperymentalna metoda czasu reakcji, a nie potwierdzony skuteczny blok. Początkowa odpowiedź bloku zawiera `status:"submitted"`, `message_submitted`, `input_frames`, `input_key:"GAME_PARADE"`, `input_released:true` i `result_requires_observation:true`; w trybie oczekiwania `status` ma wartość `waiting_for_target_attack`, a `message_submitted` pozostaje `false` do potwierdzenia okna. Późniejsze `combat_state.last_action` podaje `defense_state_observed:true`, jeśli silnik zaobserwował `isDefending` podczas wejścia, oraz `message_submitted`; to potwierdza próbę i stan obrony, ale nie dowodzi zatrzymania ani zmniejszenia obrażeń konkretnego ciosu. Odpowiedzi początkowe ataku i uniku wymagają późniejszego odczytu `combat_state`, aby sprawdzić przetworzenie i zwolnienie wejścia. Samo przetworzenie uniku również nie dowodzi uniknięcia trafienia. Oceniaj skutek na podstawie pozycji przed i po, stanu walki, HP oraz kolejności zdarzeń w `damage_history`. Nie wymuszamy trafienia ani HP.

```json
{"command":"combat_attack","target_vob_id":"<current_npc_vob_id>"}
```

```json
{"command":"combat_dodge","target_vob_id":"<current_npc_vob_id>","wait_for_attack":true,"wait_for_attack_timeout_ms":5000,"direction":"strafe_left"}
```

`combat_engage` uruchamia ograniczony lokalny kontroler. Nie wymaga żądania klienta dla każdej klatki. Kontroler utrzymuje fokus na celu, próbuje podejść wejściem do przodu, może wysłać standardową wiadomość dobycia posiadanej broni, wykonuje ograniczone próby ataku i próbuje blokować, gdy diagnostyka celu pokazuje ruch ataku. Po zgłoszeniu ataku kontroler może otworzyć guard po ataku, jeżeli cel rozpocznie ruch ataku w zasięgu uruchomienia guarda przed następną akcją. W oknie guarda o maksymalnej długości 8 s kontroler ponawia `oCMsgAttack::EV_PARADE` co 80 ms tylko wtedy, gdy cel wykonuje ruch ataku, jest wrogi i znajduje się w zasięgu. Guard zwalnia 3 s po ostatnim wykrytym ruchu ataku albo po osiągnięciu limitu 8 s. Przy zgłoszeniu guarda i w każdej klatce AI kontroler ustawia poziomy kierunek bohatera ku celowi oraz `GAME_PARADE` przed kolejną klatką AI celu; utrzymuje klawisz między klatkami AI bohatera i przywraca poprzedni stan po zamknięciu okna lub zakończeniu kontrolera. Kontroler może wykonać najwyżej jedną automatyczną próbę bloku między kolejnymi próbami ataku. Po wykorzystaniu tej obrony, gdy cel nadal atakuje, status ustawia `action_state:"waiting_for_target_recovery"` i czeka na zakończenie jego ruchu przed kontrą. `block_message_submissions` zlicza wiadomości, a `block_input_submissions` i `block_input_state_frames` zliczają klatki, w których kontroler ustawił `GAME_PARADE` i odczytał jego stan jako aktywny; sam stan obrony, wejście ani nakładanie się animacji nie dowodzi zablokowania ciosu. Po osiągnięciu `max_attack_attempts` kontroler nie wysyła następnego ataku, lecz czeka do 4 s na rozstrzygnięcie ostatniej próby i okno guarda; warunek sukcesu, próg HP, timeout i utrata celu nadal mogą zakończyć działanie wcześniej. Gdy gracz wykonuje animację ataku, obrony lub odzyskiwania po trafieniu, kontroler ustawia `action_state:"waiting_for_player_recovery"` i czeka przed kolejną próbą. Nie wybiera ani nie tworzy broni, nie wykonuje pathfindingu i nie stosuje automatycznego uniku. Na DLL 43D4 kontroler pokonał `YGOBBO_GREEN` (20→0 HP) dwoma potwierdzonymi trafieniami w 10,573 s; gracz zakończył walkę z 40/40 HP i `input_released:true`. Osobny test `first_hit` potwierdził kontratak Goblina za 5 HP (40→35), po którym kontroler zakończył działanie i zwolnił wejście. Przeciwnik atakował dalej po zakończeniu operacji i później zabił gracza (40→0), więc nie był to test śmierci bohatera podczas aktywnego kontrolera. Na wcześniejszej DLL 5AD6FBB1 uzbrojony kontroler wykonał 1 atak, wysłał 25 wiadomości guarda i zaobserwował `isDefending` przez 160 klatek; gracz pozostał przy 40/40 HP, ale Goblin nie trafił podczas guarda. Skuteczna redukcja obrażeń nie jest potwierdzona. Konfiguracja `allow_combat_control:true` jest wymagana. W trybie adaptacyjnym żądanie pojedynku bez niepustej tablicy `target_vob_ids` kończy się po neutralizacji aktualnego celu. Przekazanie dodatkowych identyfikatorów w `target_vob_ids` jawnie włącza kontynuację grupową i pozwala kontrolerowi wybierać kolejny cel. Podczas takiej walki aktywna obrona blokuje zmianę żywego celu; gdy broniony cel zniknie, umrze lub straci przytomność, kontroler anuluje jego oczekującą wiadomość obronną, przywraca poprzedni stan `GAME_PARADE` i próbuje wybrać kolejny ważny cel. Wrogość kandydata jest potwierdzana przez `IsHostile(player)` albo przez aktywne wskazanie bohatera jako jego wroga.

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

Przed pierwszą próbą ataku kontroler wykonuje krótką obserwację początkową. Odpowiedź startowa i zdarzenie `combat.controller_started` podają `opening_observation_ms`: w trybie `legacy` maksymalnie 1500 ms, ograniczone połową `no_progress_seconds`, a w trybie `adaptive` 0 ms, aby pierwszy cykl kontrolera mógł od razu rozpocząć dobywanie wyposażonej broni. Tylko `legacy`, gdy broń jest dobyta i dystans na to pozwala, może czekać do 8 s na pierwszą animację ataku celu; status wtedy raportuje `action_state:"waiting_for_target_windup"`. Adaptive obsługuje własne decyzje `Wait` i nie przekazuje ich do tej gałęzi legacy. Poprawkę gałęzi `Wait` potwierdzono w dwóch rzeczywistych próbach na x86 DLL `740B784928475C3CAC4C9CF78BBA2136B9B51E3A8346F60F133BA059B576531E`: po wykryciu ruchu Goblina `PREHIT` (12) wejście cofania i ruchu bocznego działało przez 12 klatek, przemieściło bohatera o 126,83 i 129,00 jednostki, a w pełnych 250 ms po zwolnieniu wejścia nie zarejestrowano dalszych obrażeń. Bohater miał 35/40 HP. To potwierdza te dwie reakcje ruchowe, nie natywną animację uniku ani niezawodność wobec innych ciosów. Wynik `combat_status` i końcowy wynik walki raportują liczniki `block_incoming_attack_frames_while_defending` oraz `block_incoming_attack_frames_in_guard_range`. Są to liczniki nakładania się obserwowanych klatek ataku, obrony i zasięgu; nie są liczbą zablokowanych trafień.

#### Walka autonomiczna `combat_engage` (v0.9.5)

`tactics:"autonomous"` uruchamia kontroler, który decyduje w każdej klatce AI bohatera i podaje silnikowi zwykłe klawisze. Wymaga `allow_combat_control` i okna gry na pierwszym planie. Tryb `legacy` pozostaje domyślny. Opcje, sposób działania i wyniki opisuje [przewodnik](AUTONOMOUS-COMBAT.md).

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","tactics":"autonomous","weapon":"melee","target_vob_ids":["<other_npc_vob_id>"]}
```

- `weapon` (tylko w tym trybie): `melee` (domyślnie), `ranged` albo `magic`. Brak broni, amunicji lub czaru przy starcie kończy żądanie błędem `weapon_unavailable`. Gdy amunicja albo mana skończy się w trakcie walki, bohater przechodzi na broń białą lub pięści, a plugin zapisuje zdarzenie `combat.weapon_fallback` z powodem `no_ammunition` lub `no_mana`.
- Pola `target_vob_ids`, `attack_style`, `combo_max_steps` i `allow_*` działają tak jak w trybie `adaptive`, ale domyślnie `attack_style` to `alternate`, a `combo_max_steps` to 4.
- Odpowiedź startowa podaje `tactics_status:"autonomous"`. Obiekt `tactics` w `combat_status` i w wyniku końcowym zawiera rozliczenie ciosów bohatera (`own_blows`) i przeciwników (`foe_blows`), `counterattack_hits`, zadane i otrzymane obrażenia, strzały, czary oraz liczbę objazdów i postojów.
- `combat_status` podaje też `control_keys_down`: liczbę klawiszy sterowania, które silnik uznaje w tej chwili za wciśnięte. Po zakończeniu walki powinno to być 0.
- Powody zakończenia są takie same jak w pozostałych trybach. Dodatkowo `input_unavailable` oznacza, że okno gry było nieaktywne dłużej niż 5 s.
- Zdarzenia: `combat.autonomous_maneuver`, `combat.blow_resolved`, `combat.player_parry_confirmed`, `combat.threat_registered`, `combat.approach_stalled` i `combat.weapon_fallback`.

#### Taktyki adaptacyjne `combat_engage` (v0.4.5, eksperymentalne)

Wariant kontrolny z `allow_block:true` i `allow_dodge:false` na tej DLL zginął po 15,243 s: kontroler rozpoczął przy HP bohatera 30/40 i wilka 20; bohater wykonał 2 ataki, trafił raz (wilka 20→15), a następnie otrzymał trzy trafienia po 10 HP. Jedno `EV_DEFEND` utrzymywało obronę przez 86 klatek ruchu ataku, ale 0 klatek zarejestrowano w zasięgu guarda i 0 parowań. Ostatnie trafienie z dystansu 216,8 zadało pełne 10 HP przy `isDefending:true` i `CanParade:false`. Zapis i wejście przywrócono, a ping po teście zadziałał. Wcześniejsza próba z unikami zaczynała się przy 40/40 HP i innym dystansie, dlatego nie jest to porównanie sparowane. Wynik nie potwierdza skutecznej obrony wilka i nie zastępuje testu parowania z ludzkim przeciwnikiem.

Na x86 DLL `1C9E27F3418C071A6D53CEAF263D18C8F22B90BA44DE7DF5B22453350A5C9108` rzeczywisty adaptive przeciw wilkowi zakończył pojedynek po 18,646 s kontrolera: wilk 20→0 HP w 4 atakach i 4 potwierdzonych trafieniach po 5 HP, bohater 40→40 HP, 7 wysłanych uników, bez bloków i parowań. Każdy unik wysłano przy `PREHIT` (12) na dystansie 223,6–277,3; próbka 345–351 ms później pokazywała ruch ataku 13, dystans 336,3–389,1 oraz 119,8–123,8 jednostki przemieszczenia bohatera. Historia `oCNpc::OnDamage` nie zawierała obrażeń gracza. Obserwacja wspiera możliwość skutecznego odwrotu bocznego w tym pojedynku, ale bez sparowanego testu bez uniku nie dowodzi, że unik sam spowodował chybienia. Blokowanie i parowanie pozostają niepotwierdzone.

Opcjonalne pole `tactics` przyjmuje `legacy` (domyślnie, dotychczasowa ścieżka bez zmian) albo `adaptive`. Adaptive pozostaje eksperymentalny i wymaga jawnego wskazania. Ograniczona walidacja w Gothic II na DLL SHA-256 `397969EB4B0323EB025FDCC991274232CD875886C8BA6DF97622C2C9CE4E7D6B` obejmowała jeden pojedynek z Goblinem oraz dwie walki adaptive i jedną legacy z wilkiem. Adaptive wygrał jedną walkę z wilkiem i jedną przegrał przez `no_progress`; w próbie legacy bohater zginął. Obrażenia z podejścia zmieniły HP przy starcie kontrolera, więc nie jest to ścisłe porównanie. Nie potwierdzono skutecznego bloku ani parowania; podczas `adaptive_dodge` zaobserwowano `body_state:BS_RUN`, czyli ruch, ale nie osobną animację uniku. Pojedyncza próba combo nie ma przypisanego osobnego potwierdzonego trafienia. Na DLL `7293BD761FD4860B01099AF3D261FE5AA15BD1E6E088A1CDA5B4761F3E8AAF52` próby z wilkiem nadal były nieskuteczne: bez dobytej broni kontroler wykonał 0 ataków i stracił 10 HP przed `no_progress` po 22,790 s; z dobytą bronią adaptive zadał 1 trafienie (20→15 HP) po 32,555 s i zakończył `no_progress` po 7 decyzjach uniku. Bohater miał 40 HP przy zwolnieniu wejścia, po czym wilk zadał 20 HP. W bliskiej próbie legacy na tej samej DLL również padło 1 trafienie, lecz bohater zginął podczas kontrolera po 19,631 s. To pojedyncze próby, nie dowód przewagi. DLL `B6DE082C04DCF0D7D4FFD2C1B4E605FD7A0B112388F663E8935E4011A3AD9B56` (źródła `e840d0b`) dobyła broń po 0,10 s; w jednej walce z wilkiem zarejestrowano 2 trafienia z 3 prób, HP celu 20→10 i bohatera 40→40 w czasie kontroli. Po 28,507 s `no_progress` zakończył walkę, wilk przeżył, wejście zwolniono. Natywny eksperyment `EV_DODGE` nie potwierdził uniku: wariant z `CanJumpBack` nadal przyjął dwa trafienia, a oba eksperymenty wycofano. DLL `7F844D877135E1E2C580A77BDAC8EFC430E602079EEC70205E88FC01FCCF1283` ograniczyła niski odwrót do jednego na 3 s, lecz pojedynczy test z wilkiem nadal zakończył się `no_progress` po 26,896 s (1 potwierdzone trafienie, cel 20→15 HP, bohater 20→10 HP, 5 odwrotów). Eksperymentalny build `228153F86B502BA606CBC9203F1F2F2536DD0AB26C19B2A67ABFE1A42CB912AC` z limitem jednego odwrotu zakończył rzeczywisty test z wilkiem śmiercią bohatera po 8,456 s kontroli (2 ataki, 1 trafienie, HP celu 20→15, bohatera 20→0, 1 odwrót i 1 unik). Wcześniejszy build `7F844D…` utrzymał kontrolę 26,896 s przy 10 HP i 5 odwrotach. Limit jednego odwrotu wycofano; nie należy do bieżącego kodu. Pozostałe pola są dozwolone wyłącznie z `tactics:"adaptive"`; w innym przypadku żądanie kończy się `invalid_request`.

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","tactics":"adaptive","target_vob_ids":["<other_npc_vob_id>"],"attack_style":"forward","combo_max_steps":2,"allow_block":true,"allow_dodge":true,"allow_retreat":true,"allow_strafe":true,"allow_combo":true,"allow_counterattack":true}
```

`attack_style` przyjmuje `forward`, `left`, `right` albo `alternate` (kierunek ataku przez `GAME_UP`, `GAME_LEFT`, `GAME_RIGHT`; mapowanie na ataki silnika jest niepotwierdzone). `combo_max_steps` ma zakres 1–4 (domyślnie 2). `target_vob_ids` to maksymalnie 8 dodatkowych NPC; kontroler zmienia cel po śmierci lub ogłuszeniu bieżącego albo po wyraźnej przewadze innego kandydata (zagrażający atakujący gracza ma pierwszeństwo, przerwa między zmianami 2 s). Pozostałe flagi `allow_*` mają domyślnie wartość `true` i wyłączają odpowiednie zachowania.

Adaptive traktuje `GetFightRange()` jako konserwatywną granicę wysyłania ataku. Poza nią wykonuje krótkie podejście zamiast kolejnej próby ciosu; dodatkowy cios w kombinacji wysyła tylko wtedy, gdy gracz pozostaje w tej granicy. Ta reguła oraz deduplikacja obrony na fazę ataku były obecne w testowanej DLL. W pojedynku z Goblinem odnotowano 4 trafienia z 6 prób w 23,112 s (bohater 40→35 HP). W pierwszej walce z wilkiem bohater zadał 4/4 trafienia i pokonał cel w 39,392 s, ale stracił 20 HP podczas podejścia przed startem kontrolera oraz kolejne 10 HP w trakcie walki. W powtórce z dystansu 240,7 adaptive zakończył się `no_progress` po 28,292 s, z 1 trafieniem z 2 ataków. Są to ograniczone obserwacje na jednej DLL, nie deklaracja niezawodności.

Nowszy kandydat `595C634EBC4BA70743B1ED171CAF57B639F5F622C116892E7FDD8030FCF6379E` poprawia ten wybór: rozszerzony próg `GetFightRange()+110` jest tylko obwiednią rozpoczęcia ataku, a po wejściu w natywny zasięg kontroler atakuje bezpośrednio. W teście Gothic II na Goblinie (natywny zasięg 110, dystans 87,35) pierwszy atak został wybrany od razu; cel zginął po 4 potwierdzonych trafieniach z 7 prób w 4,822 s. W poprzednim przebiegu E993 przy podobnym dystansie początkowym kontroler wykonał 20 ruchów bocznych i jeden odwrót, zanim zaczął atakować; walka trwała 13,041 s i również zakończyła się śmiercią Goblina po 4 trafieniach. HP bohatera przy rozpoczęciu kontrolera różniło się (30 vs 35), więc porównanie wskazuje poprawę konkretnej pętli krążenia i czasu, lecz nie jest ściśle sparowane. W nowym teście nie wystąpiły blok, unik ani kontra; jedna decyzja `combo_attack` nie jest osobnym potwierdzonym trafieniem. Skuteczna obrona pozostaje niepotwierdzona.

Późniejszy eksperyment DLL `421F7ABA38EA8BB8917F2923C3B0CACD7F1D986A0CA18376243575919F3D8DB2` skrócił automatyczny unik do 8 klatek AI. W rzeczywistych próbach pokonał Goblina, ale walka z wilkiem zakończyła się śmiercią bohatera; HP przy rozpoczęciu kontrolera różniło się między próbami, więc nie dowiedziono poprawy względem 16 klatek. Zmianę wycofano. Zaobserwowany ruch postaci nie dowodzi uniknięcia konkretnego ciosu.

Wariant 12 klatek AI `CE17671E6435E18593996F054D8805AEF244449B9EBD2BAB849FCAF2089BC999` trafił wilka 3/3 razy (HP 20→5), lecz zakończył `no_progress` przy 10 HP bohatera po 40,978 s. Goblina pokonał po 19,889 s (2 trafienia z 7 prób; bohater 40→30 HP). Próby nie potwierdziły skutecznego uniku, bloku ani parowania. Kolejny build `DA052E2BDE87E7904C92C6EB9FA6C357F7FFE20CB0AE87BD8E9FEB76CB924A88` wysłał czyste wejście `GAME_STRAFELEFT/RIGHT` jako unik adaptive; walka z wilkiem zakończyła się śmiercią bohatera po 25,943 s, 1 trafieniem z 3 prób i utratą 40 HP po czterech ciosach po 10 HP, rozstrzygniętych przy `victim_defending_at_resolution:false`. Wariant boczny wycofano. Bieżące źródło używa ponownie 12-klatkowego wejścia diagonalnego `GAME_DOWN`+strafe; skuteczność uniku pozostaje niepotwierdzona.

Lokalny eksperyment wprowadza ścieżkę uniku opartą na animacji silnika: przed wywołaniem `oCAniCtrl_Human::StrafeLeft/Right` sprawdzane jest `oCNpc::CanStrafe(side, -1)`. Przy bezpiecznym ruchu raportuje `movement_method:"engine_strafe_animation"`; w przeciwnym razie zachowuje diagonalny fallback wejścia. Zdarzenie `combat.adaptive_dodge_dispatched` zawiera kierunek, wynik `CanStrafe`, ruch bojowy przed/po wywołaniu, liczbę klatek wejścia i pozycję. Zmiana ruchu bojowego gracza powoduje również próbkę `combat.target_ai_frame_observed` z pozycją. Na DLL `855F7E7FA3EC1D878DB4E82493917A4A25115BCA426B4A7E4C178189A30E6392` w runtime `CanStrafe` zwróciło true, ruch bojowy zmienił się z ID 14 na 5, a późniejsza próbka pozycji różniła się o około 74 jednostki po 246 ms; potwierdza to ruch boczny, nie unik ciosu. Próba z wilkiem zakończyła się po 17,730 ms przez `no_progress` bez ataków, bohater miał 10 HP, wilk 20 HP. Windup→strike uruchomił dwa kroki boczne w odstępie 246 ms. Kolejny build `0EB9AE407D90D11919996F30CB97193E394BF06CD646CBB25B0FC492DDB952B4` (źródła `386f876`) utrzymał jeden natywny krok na ciąg ataku. W walce z wilkiem (HP bohatera 40 przy starcie kontrolera) zakończył po 20,182 ms przez `no_progress`: 0 ataków, bohater 40→30 HP, wilk 20 HP; kolejne ruchy celu 12 i 13 nie restartowały obrony. Na tej samej DLL Goblin został pokonany po 15,567 ms: 4/6 trafień, HP celu 20→0, bohatera 40→30 i dwa kroki boczne. Dwa trafienia Goblina po 5 HP bez stanu obrony nie dowodzą skutecznego uniku. Latch zapobiegł duplikacji animacji, ale nie rozwiązał utraty dystansu z wilkiem; Eksperyment DLL `8A0839708FF8C6796CE01C882290878FEF20DC08625B2BF6195BBCDB6848966E` wydłużył adaptive approach do 16 klatek i skrócił przerwę do 100 ms. W teście z wilkiem (HP bohatera 20, dystans 134,6 przy starcie) po 3,789 ms kontrola zakończyła się `player_dead`: 0 ataków, bohater 20→0 HP, wilk 20 HP; dwa trafienia po 10 HP nastąpiły przy 237,5 i 277,3 jednostki. Z powodu braku potwierdzonej poprawy wariant wycofano; bieżące źródło wraca do 8/150 ms. Nowy eksperyment zmniejsza wyłącznie adaptive margin obrony ze 100 do 50 jednostek (dla wilka granica 300→250); margines bloku legacy pozostaje bez zmian. Na DLL `82066E9398F5F752B176AE4EAF23559F41BC0B01F829B0FC34AD0A74F6339D56` w rzeczywistej walce z wilkiem (HP bohatera 30, dystans 170,7 przy starcie) obwiednia 250 uruchomiła jeden krok boczny przy 201,2 jednostki; wilk trafił bohatera za 10 HP przy dystansie 232,5, a walka zakończyła się `no_progress` po 15,825 ms (0 ataków, bohater 30→20 HP, wilk 20 HP). Wynik nie dowodzi poprawy względem obwiedni 300, bo warunki początkowe różnią się; obrona nadal nie zapobiegła temu trafieniu.

Odpowiedź startowa podaje `tactics` i `tactics_status:"experimental_unverified"`. `combat_status` i wynik końcowy zawierają obiekt `tactics` z licznikami `target_switches`, `combo_attacks`, `counterattacks`, `dodges`, `retreats`, `strafes`, `deadlock_escalations` oraz `last_decision` i `last_decision_reason`. Nowe zdarzenia: `combat.tactical_decision`, `combat.target_switched`, `combat.deadlock_suspected`. `combat.adaptive_defense_routed` raportuje m.in. `low_health_retreat_cooldown_active`. Build eksperymentalny `228153F8…` raportował dodatkowo `low_health_retreat_already_used`, lecz limit jednego odwrotu na walkę wycofano po wczesnej śmierci bohatera w teście. Bieżący kod zachowuje cooldown niskozdrowotnego odwrotu wynoszący 3 s. Zakleszczenie (brak zmiany trafień, HP i dystansu w oknie równym jednej trzeciej `no_progress_seconds`) eskaluje najpierw do okrążania, potem do odwrotu; istniejący limit `no_progress` nadal kończy walkę. Wynik `oCAniCtrl_Human::CanParade(target)` jest rejestrowany, lecz nie traktowany jako stała klasyfikacja ataku. Bieżący profil adaptive wybiera ruch ukośnie w tył i bok przeciw bestiom; w profilu humanoidalnym używa `EV_DEFEND`. Nie potwierdzono skutecznej redukcji obrażeń przez blok ani parowanie. Na kandydacie `3FC5D277598693E849D53A4E2CE316993E0BF0434E8AEBEB93D94E647819B79D` próg rozpoczęcia ataku jednoręczną bronią zwiększono do `GetFightRange()+110`, zgodnie z zachowanymi ręcznymi trafieniami sztyletem; silnik nadal rozstrzyga trafienie. Dwa testy runtime z wilkiem zakończyły się pokonaniem celu 20→0: odpowiednio 4/6 trafień w 41,113 ms i 4/7 w 30,979 ms, przy HP bohatera 40→30. Zarejestrowane trafienia zabrały po 5 HP. Przed zmianą zasięgu ten sam test adaptive nie wykonał ataku i zakończył się `no_progress`. Oba zwycięstwa miały 0 prób bloku i parowania; ruch po wejściu uniku był widoczny, ale brak dowodu, że spowodował chybienie. Zmiana HP bohatera o 10 nie ma odpowiadającego jej zdarzenia ofiary w zwróconej historii obrażeń. Te dwie walki potwierdzają wynik wyłącznie dla tej DLL; nie dowodzą przewagi nad legacy ani niezawodności. Liczba komend API (79) i protokół 1 nie zmieniają się.

Lokalny eksperyment adaptive sprawdza cel w hooku AI przed aktualizacją silnika. Gdy cel jest w `NPC_FIGHTMOVE_POSTHIT`, gracz żyje, ma dobytą broń i nie wykonuje innej akcji, a dystans mieści się w `GetFightRange()+200`, kontroler wysyła jedną zwykłą próbę `GAME_ACTION` z kierunkiem ataku. Ta reakcja może ominąć zwykły odstęp między atakami, ale zachowuje limit ataków, blokadę trwającej animacji, pojedyncze wejście oraz osobny limit kontry 900 ms. Silnik nadal decyduje o ruchu, animacji i trafieniu; nie są syntetyzowane obrażenia. Zdarzenie `combat.counter_window_attack_routed` oznacza wysłanie próby, a nie potwierdzone trafienie; `combat.counter_window_rejected` podaje powód pominięcia okna.

Na lokalnym x86 kandydacie `E2C6DB977C0837DAA8F318417DF404175EBF023EF04F4199B60693A765FA13A5` przeciw wilkowi zarejestrowano jedną próbę kontry z POSTHIT przy dystansie 258,34. Wilk został pokonany 20→0 w 16,841 s; kontroler wykonał 8 prób, 4 potwierdzone trafienia po 5 HP, bohater zakończył przy 30 HP, a wejście zwolniono. `OnDamage` potwierdza cztery trafienia, ale żadne nie zostało przypisane samej próbie kontry — pierwsze nastąpiło po późniejszym zwykłym ataku. Na tym samym kandydacie regresja Goblina zakończyła się pokonaniem 20→0 w 5,521 s, 4/7 potwierdzonych trafień, bohater zachował 40 HP, bez wysłania kontry; dwie okazje pominięto, gdy gracz sam atakował. To potwierdza w grze trasowanie pojedynczej próby kontry i zachowanie podstawowej walki z Goblinem, lecz nie potwierdza skutecznego trafienia w kontrze ani bloku/parowania. Komendy API nadal: 79; protokół: 1. Kandydat lokalny nie jest wydaniem.

Powtórki na tym samym kandydacie `E2C6…13A5`, zapisie 10 i procedurze również zakończyły się pokonaniem celów: wilk 20→0 w 12,751 s (6 prób, 4 trafienia po 5 HP, bohater 40/40 HP; jedna próba kontry wysłana przy POSTHIT/dystansie 300,09), Goblin 20→0 w 1,302 s (2 próby, 2 trafienia: 15 i 5 HP, bohater 40/40 HP, bez kontry). Łącznie na tym kandydacie: wilk 2/2 zwycięstwa, Goblin 2/2; czasy i liczba prób różniły się. Wyniki potwierdzają powtarzalność zwycięstwa w tych kontrolowanych próbach, a nie skuteczność kontry — żadne trafienie nie zostało jednoznacznie przypisane wejściu kontry. We wszystkich czterech próbach wejście zwolniono, ping po teście działał, zapisy pozostały bez zmian, a DLL i konfigurację testbedu przywrócono.

Na x86 kandydacie `0433BDE1D8FAB9D2A95160A5D39FB495FCB5CDCDFCA042D3FBB8EB5C6ACB443B` rzeczywisty test z wilkiem wykazał, że próba `EV_DEFEND` może pozostawić bohatera w stanie `isDefending`, a mimo to dopuścić 10 HP obrażeń bez efektu parowania. Zdarzenie `combat.adaptive_guard_failed` zostało wyemitowane z `next_cycle_action:dodge`; jednak ustawiony próg bezpieczeństwa zakończył walkę przy 20 HP przed następnym cyklem, więc fizycznego uniku po fallbacku nie potwierdzono. W tym trafieniu `defending_before_damage` wynosiło `true`; przypadek naprawiany tą zmianą, gdy wynosi `false`, pozostaje do osobnego potwierdzenia runtime. Zapis pozostał niezmieniony, ping po teście działał, wejście zwolniono, a testbed przywrócono.

W dwóch zwykłych testach adaptive na tym kandydacie, na slocie 1 z tym samym wyposażeniem i wilkiem 20 HP, cel został pokonany w obu: pierwszy pojedynek trwał 38,023 ms, miał 4 trafienia z 8 prób, 16 decyzji uniku, 6 wysłań ruchu i bohatera 40→30 HP; drugi trwał 21,784 ms, miał 4 trafienia z 5 prób, 8 decyzji i 8 wysłań ruchu, a bohater zachował 40/40 HP. W obu walkach nie było bloku ani parowania. W pierwszej historii obrażeń wilk zadał 10 HP w ruchu 13 z dystansu 295,75, gdy bohater nie bronił się (`CanParade:false`); w drugiej nie odnotowano trafienia w gracza. Przyczyny różnicy między losowymi przebiegami nie są rozdzielone, więc wyniki nie dowodzą przewagi ani skuteczności każdego uniku. W pierwszej walce średni odstęp klatek wyniósł 9,58 ms, maksymalny 28,68 ms; `combat_controller_tick` trwał średnio 1,17 ms, maksymalnie 5,29 ms.

Na DLL F2A7CD6C sekwencja `combat-cancel.pl.json` anulowała aktywny kontroler przed pierwszym atakiem: `combat_cancel` zwróciło `cancelled:true`, `input_released:true`, 0 prób i 0 trafień; gracz zachował 40/40 HP. Późniejsze `combat_status` zwróciło `status:"cancelled"` i `input_released:true` z `ok:false`, ponieważ cel walki nie został osiągnięty. Odpowiedź `combat_cancel` sama ma `ok:true`; klient sekwencji może asertywnie sprawdzić jej zagnieżdżone `result`.

Na DLL F2A7CD6C kontroler z limitem `max_duration_seconds:5` na żywej owcy zakończył się po 5,011 ms wynikiem `status:"timed_out"`, `reason:"timed_out"`, 2 próbami i 0 trafień. Owca pozostała 10/10 HP, gracz 40/40 HP, `input_released:true`; kolejny `ping` działał.

#### Diagnostyka płynności i czasu hooków

`combat_status` dołącza obiekt `performance` bez dodawania nowej komendy API. Zawiera `current_or_last_fight`, resetowany przy starcie kolejnej walki, oraz `process_lifetime`. Każdy zestaw raportuje odstępy czasu rzeczywistego mierzone przez `QueryPerformanceCounter` między wejściami do hooka `oCGame::RenderBlit`, przybliżone percentyle p50/p95 z górną granicą przedziału histogramu, maksimum i liczbę przerw ponad 33, 50 i 100 ms. To odstępy hooka, nie czasy prezentacji GPU.

Pole `engine_frame_time` próbuje odczytać `ztimer->frameTimeFloatSecs` przy wejściu do hooka i porównuje jego średnią ze średnim odstępem QPC. Nie jest to bezpośredni zegar świata: wartość może zależeć od pauzy, skalowania i miejsca odczytu. Współczynnik nie jest bezpośrednim pomiarem FPS ani dowodem, że klatka została wyświetlona. Do porównania tempa świata użyj osobnego pomiaru zmian `total_time_ms` w tym samym stanie gry.

`hook_time` zawiera liczbę próbek, średnią i maksimum w mikrosekundach oraz liczniki przekroczeń 1, 5 i 16 ms. Osobno mierzy hook renderowania, runtime pump, hook menu, tick kontrolera, obsługę żądań IPC, zapis odpowiedzi, diagnostykę lifecycle, obserwator AI celu, hooki AI/obrażeń/parowania oraz zrzut ekranu. `ipc_request_dispatch` mierzy walidację i wykonanie komendy na wątku gry. Odczyt i parsowanie pliku żądania (`ipc_request_read_parse`) oraz odczyt i parsowanie konfiguracji (`configuration_read_parse`) odbywają się na wątkach roboczych; ich czasy nie są czasem blokowania hooka. `ipc_cancel_check_queue` mierzy sprawdzenie ukończenia lub zakolejkowanie asynchronicznego sprawdzenia znacznika anulowania. `ipc_response_write` mierzy czas od zakolejkowania odpowiedzi do jej publikacji przez worker, łącznie z opóźnieniem kolejki i systemu plików; nie jest czasem blokowania hooka. `diagnostic_write` i `heartbeat_write` mierzą przygotowanie oraz zakolejkowanie danych na wątku gry. Oddzielny obiekt `background_file_io` podaje czasy i błędy operacji workerów dla `diagnostic_write`, `heartbeat_write` i `cancel_marker_check`. Wszystkie wskaźniki i wywołania ZenGin pozostają na wątku gry; pracownicy otrzymują wyłącznie lokalne ścieżki i dane tekstowe/JSON. Pola `*_hook_total` obejmują oryginalną funkcję silnika; odpowiadające im `*_engine_original` pozwalają oszacować część dodaną przez plugin. Pojedyncze próbki są agregowane w pamięci, bez zapisu pliku w każdej klatce i bez zatrzymywania lub skalowania czasu gry. Sam pomiar QPC wnosi niewielki narzut; porównuj buildy i próby z tym samym ustawieniem diagnostyki.

`vob_handle_resolve` mierzy całkowity czas sprawdzania uchwytu, a `vob_handle_world_scan` tylko rzeczywiste ponowne wyliczenie żywych VOB-ów. Migawka listy jest ograniczona do 50 ms i bieżącej generacji świata; rejestracja nowego VOB-a, usunięcie go ze świata lub zmiana świata ją unieważnia. Oczekujące interakcje NPC/MOB wymuszają świeże wyliczenie przed dereferencją zachowanego wskaźnika. Jak przy każdej walidacji przez adres, metryki nie eliminują hipotetycznego ponownego użycia adresu przez silnik.

### Wyposażenie, handel i interaktywne obiekty

`inventory_equip`, `inventory_unequip` i `item_drop` przyjmują `instance_id` z `inventory_list` oraz opcjonalny `name_id` jako dodatkowe sprawdzenie tożsamości przedmiotu. Wymagają `allow_world_interactions:true`. `inventory_equip` i `item_drop` używają standardowych komunikatów `oCMsgManipulate::EV_EQUIPITEM` i `oCMsgManipulate::EV_DROPVOB`; `inventory_unequip` wywołuje `oCNpc::UnequipItem`. Sprawdź zmianę przez `inventory_list`, `player_state` albo wyszukanie VOba. Wyposażenie respektuje `CanUse`. Przed zdjęciem dobytej broni użyj `weapon_sheath`: `inventory_unequip` nie usuwa przedmiotu z dłoni.

`item_drop` odrzuca wiele osobnych wpisów tej samej instancji kodem `ambiguous_inventory_item`. Silnik może zwolnić niewłaściwy wpis podczas odkładania. Pojedynczy stos pozostaje obsługiwany. Wybierz jednoznaczny stan ekwipunku przed ponowieniem.

```json
{"command":"inventory_equip","instance_id":1001,"name_id":"ITMW_TEST_SWORD"}
```

`trade_state` odczytuje aktywność widoku, sekcję, liczbę transferów, uczestników, złoto gracza i ewentualny oczekujący transfer. Pola `item_rows_available` oraz `transaction_controls_available` opisują dostępność kontrolek silnika; nie zastępują osobnych komend handlu. `trade_items` zwraca stronicowane wiersze z `row_index`, `instance_id`, `name_id`, nazwą, liczbą, wartością i zaznaczeniem; `side` przyjmuje `npc` albo `player`, a `offset` i `limit` ograniczają wynik. Przed odczytem strony gracza API rozwija ewentualny ekwipunek pozostawiony przez zapis w spakowanej reprezentacji przy użyciu silnikowego `UnpackAllItems`; `trade_transfer` wykonuje to samo przed weryfikacją wiersza. `trade_transfer` wymaga `side`, `row_index` i `instance_id`, opcjonalnie `name_id`, oraz `amount`; weryfikuje tożsamość wiersza i etapuje jeden transfer. Przed kolejnym transferem trzeba użyć `trade_commit` albo `trade_cancel`. `trade_commit` potwierdza zmianę liczby przedmiotów na podstawie stanu ekwipunku, a `trade_cancel` próbuje odwrócić oczekujący transfer i wysyła do silnika Escape, aby zamknąć widok handlu. Pole `trade_active_after` jest natychmiastową obserwacją menedżera dialogów; może być przejściowe, więc przed następną operacją odczytaj ponownie `trade_state` i otwórz handel zwykłą ścieżką dialogu, jeśli widok jest zamknięty. Transfer, commit i cancel wymagają `allow_dialogue_control:true` oraz `allow_world_interactions:true`; nie wykonuj ich ponownie automatycznie.

Po odwróceniu transferu `trade_cancel` sprawdza stan przedmiotów i przywraca zapisane saldo złota, jeżeli odwrotny transfer zastosował inną cenę. Przy cofaniu sprzedaży, gdy silnik nie może odkupić przedmiotu z powodu salda, API może tymczasowo uzupełnić złoto do wartości przedmiotu. Limit tej operacji wynosi 1 000 000. Po potwierdzeniu przywracane jest pierwotne saldo; niestandardowe ceny silnika mogą uniemożliwić cofnięcie. Gdy silnik nie przeniesie żadnego przedmiotu ani złota, `trade_transfer` zwraca `trade_transfer_rejected` i nie tworzy oczekującej transakcji.

Na buildzie 43D4 runtime Gothicu z handlarzem Orlanem potwierdził sprzedaż sztyletu i commit: ekwipunek gracza 1→0, złoto 0→1, oferta NPC 1→2. Kupno jednej strzały zmieniło zapas NPC 21→20, ekwipunek gracza 0→1 i złoto 1→0; trade_cancel cofnął zakup (NPC 20→21, gracz 1→0, złoto 0→1) i zamknął handel. Na wcześniejszym buildzie 883D anulowanie sprzedaży nie powiodło się z powodu braku złota na transfer odwrotny, po czym commit potwierdził sprzedaż. Rollback sprzedaży należy sprawdzić z odpowiednim zapasem złota. Handlu nie powtórzono na B9F0E1E9. Późniejszy runtime na kandydacie 6DAC53FE zaliczył sekwencję Orlana 23/23: sprzedaż z commit (sztylet 1→0, złoto 0→1) oraz kupno z commit (strzały NPC 21→20, gracz 0→1, złoto 1→0). Rollbacku sprzedaży nie testowano na tej DLL.

`mob_inspect` i `lock_state` wymagają dokładnie jednego z pól `name` albo `vob_id`. `mob_inspect` odczytuje stan, schemat, funkcje stanu, zajętość, użytkowników i dostępność obiektu `oCMobInter`. Dla mobów raportuje też `configured_trigger_target`, `resolved_trigger_target` oraz `trigger_target_resolution` (`not_configured`, `resolved_by_name` albo `unresolved`). Podczas rejestrowania zdarzeń udana inspekcja emituje `world.mob_observed` z tym snapshotem. `lock_state` wymaga obiektu pochodnego od `oCMobLockable` i dodatkowo raportuje blokadę, wymagany klucz oraz ocenę `CanOpen`. Pole `pick_sequence_disclosed` jest zawsze `false`; API nie podaje kombinacji zamka ani nie wykonuje wytrychu. Historia interakcji jest niedostępna.

### Triggery

`trigger_search` obsługuje `name_contains` i `class_contains` do 128 znaków, `limit` 1–100 (domyślnie 25), `offset` 0–100000 oraz `scan_limit` 1–200000 (domyślnie 20000). Skan ma wewnętrzny limit 15 ms i może zwrócić częściowe wyniki (`scan_truncated`, `scan_time_limited`). Wyniki zawierają uchwyt VOba, nazwę, klasę, pozycję i skonfigurowany cel.

`trigger_inspect` wymaga dokładnie jednego `name` albo `vob_id`. Dla triggerów raportuje dostępne filtry, liczniki i opóźnienia, lecz `activation_history_available:false` i `dynamic_script_links_enumerated:false`. Dla `zCCodeMaster` pole `code_master` zawiera nazwę celu porażki, flagi `order_relevant`, `untrigger_cancels` i `first_false_is_failure`, listę `configured_slaves` z indeksem, nazwą, rozwiązaną referencją VOba i wynikiem wyszukania po nazwie oraz liczniki `num_slaves_configured`, `num_slaves_triggered_raw` i `num_slaves_triggered_clamped`. `triggered_slave_vob_ids` przedstawia sloty uchwytów silnika. Gdy `order_relevant:false`, odczytywane są wszystkie sloty, w tym puste (`null`); licznik surowy dotyczy postępu trybu uporządkowanego i może pozostać zerowy. W trybie uporządkowanym lista jest ograniczona licznikiem. `triggered_list_truncated` sygnalizuje wartość licznika poza bezpiecznym zakresem. Dla pozostałych klas `code_master` ma wartość `null`. Są to snapshoty konfiguracji i stanu, nie historia aktywacji; dynamiczne powiązania skryptowe nadal nie są enumerowane. Udana inspekcja podczas rejestrowania emituje `world.trigger_observed` jako snapshot. Inspekcja jest pasywna: nie aktywuje triggera ani movera. Nie istnieje komenda bezpośredniej aktywacji triggera.

### Zdarzenia w kandydacie v0.4.0

Podczas aktywnego rejestrowania udane jawne `journal_read` emituje `world.journal_observed` jako `result_observation`. Zdarzenie zawiera zakres strony oraz metadane tematów: tytuł, sekcję, status, liczbę wpisów i `entries_fingerprint`; nie zawiera tekstu wpisów. Pierwszy odczyt strony tworzy baseline. Zmiana tej samej strony emituje `world.journal_state_transition` z wartościami `before`, `after` i `observation_method:"journal_read_sampling"`. Cache identyfikuje stronę przez świat, sekcję, `offset` i `limit`, przechowuje maksymalnie 64 strony na sesję oraz resetuje się przy `events_start`/`events_stop`. Kategoria `journal_observation` jest zwracana przez `events_start`. Runtime Gothica na wcześniejszej DLL `B3F2EEF0` potwierdził dwa filtrowalne zdarzenia obserwacji po dwóch odczytach tej samej strony. Strona nie zmieniła się, więc emisja zdarzenia przejścia stanu pozostaje niepotwierdzona. Są to jawne próbki, dlatego zmiany między wywołaniami `journal_read` mogą zostać pominięte; tekst wpisów można pobrać osobnym odczytem. Nie dodano komendy API.

Hook `oCAniCtrl_Human::StartParadeEffects` emituje `combat.parry_effect` przy każdym zarejestrowanym wywołaniu na kontrolerze animacji bohatera. Sam callback nie rozstrzyga, czy bronił się bohater, czy przeciwnik parował jego cios. Zdarzenie zawiera `player_defensive_attribution_confirmed` i `attacker_in_parade_move`; licznik `parry_effects` w `combat_state` i wyniku kontrolera zwiększa się tylko wtedy, gdy przed lub po callbacku widać stan obrony/animację parady bohatera, a śledzony przeciwnik nie jest w `NPC_FIGHTMOVE_PARADE`. Nawet potwierdzone przypisanie efektu nie dowodzi uniknięcia obrażeń — trzeba osobno sprawdzić HP i `combat.damage_resolved`. Audyt v0.9.5 ustalił, że silnik wywołuje tę funkcję na kontrolerze atakującego, więc zdarzenie opisuje cios bohatera sparowany przez przeciwnika. Parowanie wykonane przez bohatera potwierdza `combat.player_parry_confirmed`.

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


## Komendy dodane w v1.1.0

Wersja 1.1.0 dodaje 12 komend, razem jest ich 97. Protokół 1, dotychczasowe komendy, pola żądań i odpowiedzi pozostają bez zmian.
Nowe komendy zmieniające stan odpowiadają dopiero po zaobserwowaniu skutku: `result_confirmed:true` oznacza, że skutek nastąpił.
Gdy skutku nie widać w wyznaczonym czasie, odpowiedź ma `ok:false`, `error_code:"operation_unconfirmed"`
i `action_submitted:true`. Odczytaj wtedy stan i nie powtarzaj czynności bez sprawdzenia.

Zwykłe czynności gracza wymagają `allow_world_interactions`, `allow_player_control` lub `allow_combat_control`.
Przygotowanie testów to osobne uprawnienie `allow_test_setup`, a wykonanie warunków dialogów `allow_script_conditions`.

| Komenda | Rodzaj | Uprawnienie | Działanie |
| --- | --- | --- | --- |
| `item_inspect` | odczyt | — | Właściwości przedmiotu |
| `container_state` | odczyt | — | Zawartość otwartej skrzyni, zwłok lub okna ekwipunku |
| `container_transfer` | czynność gracza | `allow_world_interactions` | Wyjęcie lub włożenie przedmiotów |
| `container_close` | czynność gracza | `allow_world_interactions` | Zamknięcie skrzyni, zwłok lub okna ekwipunku |
| `npc_loot` | czynność gracza | `allow_world_interactions` | Przeszukanie martwej lub nieprzytomnej postaci |
| `document_state` | odczyt | — | Treść otwartej mapy, listu, książki lub tablicy |
| `document_close` | czynność gracza | `allow_world_interactions` | Zamknięcie dokumentu i odejście od pulpitu |
| `transform_end` | czynność gracza | `allow_world_interactions` | Powrót z przemiany w zwierzę |
| `lock_pick` | czynność gracza | `allow_world_interactions` | Jeden ruch wytrychem |
| `player_sneak` | czynność gracza | `allow_player_control` | Trwałe skradanie |
| `combat_finish` | czynność gracza | `allow_combat_control` | Dobicie nieprzytomnej postaci |
| `game_options` | odczyt | — | Ustawienia gry z pamięci silnika |

### Skrzynie i zwłoki

Skrzynię otwiera `vob_interact`, a zwłoki lub nieprzytomną postać `npc_loot`. Bohater musi stać obok, ze schowaną bronią.
Otwarte okno blokuje ruch: `player_move`, `player_walk_to` i `player_navigate` zwracają wtedy `player_movement_locked`.

```json
{"id":"loot-1","command":"npc_loot","protocol_version":1,"vob_id":"w1-v2"}
{"id":"loot-2","command":"container_state","protocol_version":1}
{"id":"loot-3","command":"container_transfer","protocol_version":1,"direction":"take","instance_id":6709,"amount":2}
{"id":"loot-4","command":"container_transfer","protocol_version":1,"all":true}
{"id":"loot-5","command":"container_close","protocol_version":1}
```

`container_state` podaje `open`, `kind` (`chest`, `corpse`, `unconscious`, `inventory` lub `steal`), `container_id`,
`owner_vob_id`, `empty` i `items`. `container_id` przekazany do `container_transfer` chroni przed użyciem innego okna (`stale_container`).
`container_transfer` podaje dla każdego przedmiotu ilości przed i po, osobno u bohatera i w pojemniku.
`all:true` zabiera wszystko. Opróżnione zwłoki zamykają okno same, tak jak w grze. Puste zwłoki zwracają `status:"empty"` i nie otwierają okna.
Noszony pancerz i wyposażona broń zostają przy zwłokach zgodnie z zasadami silnika. Trofea zwierząt zależą od umiejętności bohatera i skryptów.

`npc_interact` służy wyłącznie do rozmowy. Dla zwłok i nieprzytomnych zwraca `target_not_talkable`.
Dojście do postaci kończy się 150 jednostek przed nią, a `tolerance` dodaje się do tej odległości. Rozmowa sięga 300 jednostek, dlatego przed nią używaj `tolerance` do 100.
`navigation.interaction_ready:false` po dojściu oznacza, że postaci nie można teraz zagadnąć, na przykład dlatego, że zasłania ją pulpit. Podejdź wtedy z innej strony.

### Interakcje z obiektami

`vob_interact` nadal odpowiada od razu wartością `status:"submitted"`. Z `wait_for_result:true` czeka, aż silnik rozpocznie interakcję,
i zwraca `status:"started"` albo błąd `interaction_not_started`. Przed interakcją dojdź do obiektu przez `player_navigate` z jego `vob_id`
i sprawdź wynik. `interaction_ready` oznacza, że bohater stoi we właściwym miejscu. Po `movement_unsettled` lub `interaction_unavailable`
bohater nadal wyhamowuje albo stoi źle: powtórz dojście, a dopiero potem interakcję. W takim miejscu silnik odmawia też po naciśnięciu klawisza. Obiekt z `use_with_item` potrzebuje przedmiotu z ekwipunku.
Silnik przenosi go do ręki już przy sprawdzaniu, czy interakcja jest możliwa, także przy `include_interaction_position`.

### Dokumenty

Mapy, listy, książki i tablice otwiera `inventory_use`, a pulpit z księgą `vob_interact`. `document_state` podaje `open`
i `documents` z polami `kind` (`map` lub `text`), `level` mapy, `page_count` oraz `pages` z tekstem widocznym w grze.
`document_close` zamyka dokument, a przy pulpicie bohater odstępuje od niego.

### Przedmioty

`item_inspect` przyjmuje `vob_id` przedmiotu w świecie, `instance_id` przedmiotu z ekwipunku lub `instance`, czyli nazwę ze skryptu.
Zwraca kategorię, wartość, obrażenia i ochronę według typów, wymagania, zmiany atrybutów, opis z gry, czar oraz funkcje skryptu.
`inventory_list` podaje dodatkowo `equipped`, `spell_slot` i `category_name`. `inventory_unequip` zdejmuje także pierścienie,
amulety, pasy i runy. `inventory_equip` dla założonego przedmiotu zwraca `status:"already_equipped"` i niczego nie zmienia. `item_drop` przyjmuje opcjonalne `amount`; bez niego upuszcza cały stos.

### Wytrychy

Bohater musi znać umiejętność, mieć `ITKE_LOCKPICK` i trzymać zamek po `vob_interact`. `lock_pick` z `direction` równym `left` lub `right`
wykonuje jeden ruch przez zwykłe wejście gry. `outcome` ma wartość `correct`, `wrong` lub `unlocked`. Błędny ruch zeruje postęp,
a wytrych może się złamać (`lockpick_broken`). Kombinacja zamka nie jest ujawniana.

### Skradanie, dobijanie i przemiana

`player_sneak` z `enabled:true` włącza skradanie, które utrzymuje się w kolejnych ruchach i nawigacji aż do `enabled:false`.
`player_move`, `player_walk_to` i `player_navigate` przyjmują też `sneak:true`: skradanie trwa wtedy tylko przez tę operację,
a `sneak_kept` podaje, czy silnik utrzymał je przez cały czas. Bez umiejętności silnik odmawia (`sneak_unavailable`). Odmowa bywa też chwilowa: silnik włącza skradanie tylko stojącemu lub biegnącemu bohaterowi, gdy nie trwa inna animacja, na przykład chowanie listu. Klawisz skradania działa tak samo. Powtórz wtedy komendę po pół sekundy.

`combat_finish` wymaga dobytej broni białej i nieprzytomnej postaci obok bohatera. `weapon_draw` przyjmuje `weapon_type:"fist"`,
a `weapon_sheath` kończy także walkę na pięści.

Rzucenie zwoju przemiany przez `player_move` kończy się wynikiem `player_transformed`. `transform_end` przywraca postać człowieka
i podaje nowy uchwyt bohatera w `player_vob_id`.

### Śmierć bohatera

`menu_open` z `open_main_menu:true` i `confirm_open_main_menu:true` działa także po śmierci bohatera. Dalej prowadzi zwykła ścieżka:
`menu_select`, `menu_open` i `save_load`.

Przy otwartym oknie lub dokumencie menu się nie otworzy i odpowiedź ma `game_state_blocked`. Najpierw użyj `container_close` albo `document_close`.

### Rozmowy

`dialogue_choices` podaje wszystkie opcje rozmowy, do 64, także te poniżej widocznej części listy, i pole `waiting_for_selection`. Wartość `false` oznacza, że trwa kwestia, a lista pochodzi z poprzedniego wyboru.
Przed `dialogue_select` zaczekaj na `true`.

### Dane dla twórców modów

`game_state` podaje `time` (`day`, `hour`, `minute`, `night`) i `weather` (`state`, `intensity`, `precipitation_blocked`).
`player_state` podaje `protection` i `interface`: przemianę, tryb ruchu, zapas powietrza, otwarte okno, dokument i dostępność sterowania.

`npc_inspect` przyjmuje dodatkowe pola logiczne:

| Pole | Dodaje |
| --- | --- |
| `include_details` | Atrybuty, ochronę, poziom, umiejętności, zmienne `aivar` z nazwami i nastawienie do bohatera |
| `include_routine` | Plan dnia: godziny, funkcję, punkt i bieżący wpis |
| `include_full_inventory` | Cały ekwipunek bez jego rozpakowywania; limit w `full_inventory_limit` |
| `evaluate_conditions` | Wynik warunku każdego wpisu dialogu i `offered_now`; wymaga `include_dialogue_infos:true` |

`evaluate_conditions` uruchamia funkcje warunków ze skryptów moda. Warunek może zmienić stan gry, dlatego wymaga osobnego
uprawnienia `allow_script_conditions`. Pozostałe pola to zwykły odczyt.

`game_options` bez `section` zwraca nazwy sekcji, a z `section` i opcjonalnym `keys` ich wartości. `file` wybiera `gothic` albo `mod`. Puste wiersze i komentarze pliku ustawień są pomijane, a z nazw różniących się tylko wielkością liter zostaje pierwsza.

### Rozszerzenia test_setup

`set_attribute`, `set_guild`, `give_item` i `remove_item` przyjmują opcjonalny `vob_id` innej postaci.
`give_item` przyjmuje też `vob_id` skrzyni i wkłada przedmiot bez jej otwierania, także do zamkniętej. Nowe akcje:

| Akcja | Pola | Uwagi |
| --- | --- | --- |
| `set_attitude` | `vob_id`, `attitude`: `hostile`, `angry`, `neutral` lub `friendly` | Skrypty postaci mogą zmienić nastawienie ponownie |
| `remove_npc` | `vob_id`, `confirm_remove:true` | Cofnięcie wymaga ponownego wczytania świata |
| `set_weather` | `weather`: `rain` lub `clear` | Niebo zmienia się stopniowo; skutek podaje `game_state.weather` |

`set_talent` zna także `foreign_language` i `wisp_detector`. `restore` cofa zmiany również u innych postaci.

### Błędy dodane w v1.1.0

| Kod błędu | Znaczenie |
| --- | --- |
| container_not_open / document_not_open | Nie ma otwartego okna albo dokumentu. |
| stale_container / stale_container_item | Otwarte jest inne okno albo przedmiotu już w nim nie ma. |
| container_transfer_unconfirmed / container_transfer_rejected | Ilości po operacji nie zgadzają się z żądaniem albo silnik odmówił. |
| target_not_talkable / target_not_lootable | Postać jest martwa lub nieprzytomna przy rozmowie albo żywa przy przeszukiwaniu. |
| weapon_drawn / player_busy | Najpierw schowaj broń, pięści lub czar przez `weapon_sheath` albo zaczekaj, aż bohater stanie. |
| target_not_unconscious / target_already_dead / melee_weapon_required | Warunki dobicia nie są spełnione. |
| not_transformed | Bohater nie jest przemieniony. |
| sneak_unavailable | Silnik nie pozwala się teraz skradać. |
| lock_not_engaged / lock_requires_key / lock_already_open / lockpick_required / skill_required | Warunki użycia wytrycha nie są spełnione. |
| item_equipped / insufficient_items / inventory_full | Przedmiot jest założony, jest go za mało albo bohater go nie uniesie. |
| interaction_not_started | Silnik nie rozpoczął interakcji; podejdź ponownie, stań przed obiektem, twarzą do niego, i powtórz. |
| focus_not_kept | Silnik wybrał inny cel niż wskazany w `vob_focus`. |
| player_movement_locked | Otwarte okno, dokument lub rozmowa blokuje ruch. |
| operation_unconfirmed | Czynność wysłano, ale jej skutku nie zaobserwowano w czasie. |
| option_section_not_found / weather_unavailable | Brak sekcji ustawień albo świat nie ma pogody. |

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

## Zgodność v0.4.5 z v0.4.0

Kandydat zachowuje wszystkie 79 nazw komend z v0.4.0 i protokół 1. Żądania bez `protocol_version` nadal oznaczają wersję 1. Dodatkowe pola diagnostyczne odpowiedzi opisują stan kontrolera i czas wykonywania. Klienci powinni ignorować nieznane pola. Tryb adaptive w `combat_engage` jest eksperymentalny. Zmiany stanu wymagają odpowiednich uprawnień, domyślnie wyłączonych.

Opcjonalne pole `include_interaction_position:true` w `mob_inspect` i `lock_state` dodaje `interaction_position` (wektor lub null) oraz `can_interact_now` według CanInteractWith. Pozycja może być niedostępna z większej odległości. `available_for_player` opisuje inny warunek i nie gwarantuje interakcji. Silnik może uwzględniać wymagany przedmiot i warunki skryptowe.

Wybór głównego tematu menu obiektu jest przekazywany do menedżera informacji silnika. Efekt przepisu może nastąpić później, dlatego sprawdź stan ekwipunku po zakończeniu działania.
