[🇵🇱 Polski](AUTOMATED-TESTING.md) | [🇬🇧 English](AUTOMATED-TESTING.en.md)

Porównania, statystyki, checkpointy i replay opisuje [przewodnik v0.8.0](ADVANCED-TESTING.md).

## Ścisłe porównania i przywracanie

Porównania zachowują typy JSON. Liczba, tekst i wartość logiczna są odrębne. Brak pola nie spełnia `equals`, `not_equals` ani `truthy`; sprawdzaj go przez `exists`. Operatory liczbowe wymagają skończonych liczb. Wartości `null`, `false`, zero, pusty tekst i puste kolekcje mają fałszywą wartość `truthy`. Nieprawidłowe odwołania do przyszłych kroków i błędne definicje asercji są odrzucane przed wykonaniem.

Zestaw sprawdza identyfikator operacji, slot, zmianę generacji świata i potwierdzenie wczytania, a następnie porównuje statystyki, gildię i ekwipunek z pierwszym potwierdzonym stanem danego slotu. Opcjonalny `-BaselineChecksJson` przyjmuje wspólną tablicę obiektów `command`, `payload`, `path`, `equals`. `-BaselineChecksBySlotJson` przyjmuje obiekt, którego kluczami są numery slotów, a wartościami tablice takich kontroli. Odcisk zostaje zapisany dopiero po zaliczeniu kontroli. Pierwszy odczyt sam w sobie nie identyfikuje zawartości zapisu. Po niezgodności zestaw się zatrzymuje. Menu jest otwierane przez lokalne API gry w oznaczonym testbedzie. Brak potwierdzenia otwarcia kończy przywracanie błędem.

```powershell
-BaselineChecksBySlotJson '{"1":[{"command":"player_state","path":"progression.attributes.strength","equals":10}],"2":[{"command":"player_state","path":"progression.attributes.strength","equals":35}]}'
```

Slot scenariusza `initial_save_slot` musi zgadzać się z `-BaselineSlot`, jeśli podano oba. Bez globalnego slotu każdy scenariusz mutujący musi wskazać własny. `-ValidateOnly` sprawdza strukturę i konflikty slotów bez uruchamiania gry.

Po błędzie sekwencja pomija niebezpieczne operacje porządkowania. Cofnięcie `test_setup` po zwykłej nieudanej asercji wymaga ponownego potwierdzenia świata. Po niejednoznacznej mutacji lub zmianie świata przywróć zapis bazowy. Raporty nie nadpisują istniejących plików.

# Automatyczne testowanie modów

Sekwencje wykonuje klient PowerShell 7. Plugin nadal obsługuje pojedyncze żądanie IPC na raz. Wykonanie sekwencji nie wymaga działającego agenta AI. Używaj izolowanej kopii Gothic II i osobnego zapisu bazowego. Operacje zmieniające stan wymagają konfiguracji pluginu oraz jawnej zgody klienta.

## Pierwsze uruchomienie

Uruchom grę w testbedzie, wczytaj sterowalny świat i sprawdź `ping`. W poniższych przykładach `$gameRoot` wskazuje katalog izolowanej gry, a `$results` nowy pusty katalog wyników.

```powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\automated-readonly.json -GameRoot $gameRoot -ResultPath .\build\readiness.json
& .\client\powershell\Invoke-DevBridgeTestSuite.ps1 -SuitePath .\tests\sequences\automated-suite.json -ResultDirectory $results -GameRoot $gameRoot -AllowMutations -BaselineSlot 1 -ConfirmBaselineRestore
```

W drugim przykładzie slot 1 musi być istniejącym, dedykowanym zapisem testowym. Zestaw wczytuje go przed i po każdym teście zmieniającym stan. Nie zapisuje gry. Sprawdź zawartość sekwencji przed użyciem. `-ValidateOnly` sprawdza format bez połączenia z grą. `-CancelFile` przerywa kolejne kroki po utworzeniu wskazanego pliku.

Zestaw otwiera menu wczytywania przez API gry w oznaczonym, izolowanym testbedzie. Jeśli nie może potwierdzić procesu lub menu, zatrzymuje się. Wymaga włączonych `allow_menu_control` i `allow_save_operations`. Nie uruchamiaj go podczas zwykłej rozgrywki.

## Format

Wersja 1 pozostaje obsługiwana. Wersja 2 dodaje parametry, powtórzenia, warunki, oczekiwanie i porządkowanie. Nazwy komend są ograniczone do API. Parametry zastępują wartości, nigdy nazwy komend lub identyfikatory kroków.

Opcjonalne `required_world` sprawdza nazwę zwróconą przez `game_state`. `initial_save_slot` wskazuje zapis bazowy dla zestawu. Przy bezpośrednim uruchomieniu najpierw wczytaj ten zapis i potwierdź to przez `-BaselineRestored`. Powtórzenia sekwencji mutujących wykonuj przez `repeat` w zestawie, aby każda próba zaczynała się od zapisu bazowego.

```json
{
  "sequence_version": 2,
  "name": "Readiness",
  "max_duration_seconds": 45,
  "requires_mutations": false,
  "parameters": { "expected": 1 },
  "repeat": { "count": 2, "stop_on_failure": true },
  "steps": [
    { "id": "ping", "phase": "precheck", "command": "ping", "timeout_seconds": 8,
      "assertions": [{ "path": "protocol_version", "equals": "${expected}" }] }
  ]
}
```

`phase` oznacza `prepare`, `precheck`, `action`, `verify` lub `cleanup`. Kroki `precheck` i `verify` muszą być tylko do odczytu. Umieść porządkowanie w `cleanup_steps`. Samo przyjęcie komendy nie potwierdza skutku. Sprawdzaj efekt osobnym odczytem. `test_setup` oznacza sztuczne przygotowanie i nie dowodzi naturalnego przebiegu zadania.

Wartość `"${name}"` zachowuje typ parametru. Obiekt `{"$ref":"step.path"}` pobiera wartość z wcześniejszej odpowiedzi. `run_if` sprawdza wcześniejszą odpowiedź przy użyciu `equals`, `not_equals`, `greater_than`, `less_than`, `contains`, `exists` lub `truthy`. Warunki można łączyć przez `all` i `any`.

Fałszywy warunek pomija krok. Pominięcie warunkowego kroku oznacza `UNAVAILABLE` dla scenariusza. Raport odróżnia niespełniony warunek od brakujących danych.

Asercje obsługują powyższe operatory oraz `approximately` z obiektem `value` i nieujemnym `tolerance` oraz `changed_from` z odwołaniem `step.path`. `wait_for` zawiera komendę tylko do odczytu, `timeout_seconds`, opcjonalne `interval_ms`, `payload` i `assertions`. Oczekiwanie jest ograniczone czasem całej sekwencji. `expect_error_code` pozwala sprawdzić oczekiwane odrzucenie.

## Przygotowanie i fabuła

`test_setup` jest domyślnie wyłączone. W izolowanej konfiguracji włącz `allow_test_setup`. Profile i działania opisuje [Konfiguracja testów](TEST-SETUP.md). Ustawiaj atrybuty, talenty, postęp, gildię i przedmioty tylko jako warunki początkowe. `set_daedalus_int`, `set_daedalus_float` i `set_daedalus_string` wymagają jawnej listy `test_setup_symbols` w lokalnej konfiguracji. Tablica wymaga `element_index`. Zapisywane są wyłącznie globalne, niebędące stałymi zmienne właściwego typu. Ciągi muszą być reprezentowalne w Windows-1250.

Odczytuj warunki dialogu przez `npc_inspect` i `dialogue_choices`. Wybieraj aktualny temat przez `dialogue_select`, a skutki sprawdzaj przez `journal_read`, `daedalus_read` i `inventory_list`. Śledzenie `script_trace` oraz obserwacje `monitor` i `events_read` dostarczają dodatkowych dowodów. Zmiana zmiennej nie wykonuje zależnych skryptów i może nie odtworzyć całego stanu fabuły. Nie ustawiaj wyniku testowanego zadania podczas przygotowania.

Do zastępowania NPC testowych użyj `spawn_npc` z potwierdzeniem i poprawną instancją oraz waypointem. Utworzony NPC i skutki dialogu wymagają wczytania bazowego zapisu. Nie ma bezpiecznego ogólnego usuwania fabularnych NPC ani edycji świata ZEN.

Przykład odczytu zmiennej i dziennika w podstawowym Gothic II

```powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\automated-story-observe.json -GameRoot $gameRoot -ResultPath .\build\story-observe.json
```

Przykład odczytuje `CONSTANTINO_TEACHALCHEMY` i dziennik. Inny symbol można podać przez `-ParametersJson`. Odczyt nie potwierdza naturalnego ukończenia zadania. Do tego potrzebne są dialog, działanie i osobna asercja skutku.

## Wyniki i bezpieczeństwo

Raport JSON zawiera odpowiedzi kroków, czas, kategorie błędów, fazy i dostępne informacje o kompilacji. Przy powtórzeniach zawiera statystyki. Zestaw zapisuje `suite.json`, `suite.md` oraz raporty poszczególnych prób. Wyniki zestawu obejmują PASS, FAIL, PARTIAL, SKIPPED, ERROR i NOT RUN. Błędy transportu lub przygotowania nie dowodzą błędu moda. Brak zdarzenia w ograniczonym buforze nie dowodzi, że nie wystąpiło.

Mutacje wymagają `-AllowMutations`. Zestaw mutujący wymaga dodatkowo jawnego slotu i `-ConfirmBaselineRestore`. Nie ponawia automatycznie mutacji o nieznanym wyniku. Sekwencje mutujące nie mogą być automatycznie wznawiane z checkpointu. `test_setup restore` cofa tylko obsługiwane wpisy i zgłasza pominięte operacje. Po nieodwracalnym działaniu, zmianie świata lub niejednoznacznym wyniku wczytaj zapis bazowy. Nie nadpisuj zapisów użytkownika. Przywracanie zestawu zatrzymuje się po niepotwierdzonym wczytaniu.

Anulowanie lub przekroczenie limitu czasu przekazuje sygnał aktywnemu klientowi IPC i daje mu krótki czas na zwolnienie blokady. Nieznany wynik operacji zmieniającej stan jest oznaczany jako `AMBIGUOUS`. Odczyty stanu podczas wczytywania zapisu mogą być ponawiane w granicach limitu czasu.

Sekwencje v2 zmieniające stan sprawdzają przed krokami dostępność gracza, śmierć, ładowanie, nazwę świata i generację uchwytu gracza. Zmiana między próbkami może pozostać niezauważona. Używaj zapisu bazowego i sprawdzaj skutki niezależnie. Wznowienie sekwencji tylko do odczytu może zawierać starsze obserwacje.

Limity obejmują 64 kroki, 16 kroków porządkowania, 20 powtórzeń sekwencji, 32 pozycje i 64 wykonania zestawu. Pliki scenariuszy mają ograniczony rozmiar. Nie umieszczaj kodu systemowego w danych scenariusza. Raporty mogą zawierać prywatne dane moda. Przechowuj je lokalnie poza publicznym repozytorium.
