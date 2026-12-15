🇵🇱 Polski | [🇬🇧 English](HUMAN-COMBAT-RECORDER.en.md)

# Rejestrator walki prowadzonej przez człowieka

Rejestrator zapisuje obserwacje walki sterowanej normalnie przez gracza. Zapis może posłużyć do porównania kolejności wejść, animacji i reakcji silnika podczas późniejszego strojenia kontrolera. Nie steruje postacią ani nie zmienia stanu gry.

## Wymagania i ograniczenia

- Gra musi działać z pluginem DevBridge, a lokalna konfiguracja musi wskazywać właściwy katalog wymiany IPC.
- Nagrywanie jest jawne i uruchamiane przez `events_start` z `combat_trace:true`. Bufor zdarzeń jest ograniczony; przepełnienie oznacza utratę wcześniejszych próbek.
- Hook odczytuje logiczne stany akcji `zCInput` w `oCAIHuman::DoAI`. Nie zapisuje fizycznego klawisza ani surowego wejścia urządzenia.
- Próbki powstają, gdy bohater ma wybranego wroga lub wrogiego celu w fokusie. Próbkowany jest jeden aktualny cel.
- Rejestrator pomija klatki, w których DevBridge wykonuje własne sterowanie. Próbka łączy wejście odczytane przed AI silnika ze stanem postaci odczytanym po jego wykonaniu.
- Zdarzenia zawierają pozycje, kierunek, dystans, HP, stan walki i obrony, tryb broni, aktywne animacje, logiczne wejścia oraz źródło wyboru celu (`player_enemy` lub `focus_vob`) i relacje wrogości odczytane z silnika. Pole `player_can_parade_target` zapisuje wynik `oCAniCtrl_Human::CanParade` dla bieżącego celu w chwili próbki; `null` oznacza brak kontrolera animacji albo martwy/nieprzytomny cel. To migawkowa ocena silnika, nie dowód, że późniejsze wejście obronne zdążyłoby zablokować konkretny cios. Źródło i relacje celu pomagają oddzielić wroga wskazanego przez silnik od NPC jedynie skupionego w polu widzenia; same nie dowodzą agresywnego zachowania. Krótsze stany wejść między wywołaniami AI mogą nie zostać uchwycone.
- Runtime w izolowanym Gothicu potwierdził emitowanie źródła celu i relacji wrogości. Wykryto też, że martwy NPC może pozostać fokusem; kandydat `73A64CE2` zapisuje przejście do śmierci raz i pomija kolejne próbki tego samego martwego celu. Potwierdził to krótki test: 63 próbki bez przepełnienia, jedna próbka Goblina w stanie martwym i brak dalszych próbek tego celu. To potwierdza filtrowanie rejestratora, nie skuteczność walki ani każdej diagnostyki silnika.
- Trzy zachowane, nieprzepełnione nagrania zawierają łącznie 788 próbek walki (507, 218 i 63) oraz 12 zdarzeń obrażeń. Główny ślad 507-próbkowy potwierdza cztery trafienia bohatera w Goblina po 5 HP i dwa trafienia Goblina w bohatera po 5 HP. W żadnym z trzech nagrań nie zarejestrowano `GAME_PARADE`, `player_can_parade_target:true`, `player.defending:true` ani zdarzeń `combat.block_observed`, `combat.block_unconfirmed` lub `combat.parry_effect`. Dane nadają się do analizy tempa ataku, dystansu i zmian HP, ale nie pozwalają wyprowadzić reguł obrony. Brak takich obserwacji nie dowodzi usterki rejestratora; nagrania nie zawierają widocznej próby obrony. Skuteczna defensywa pozostaje niepotwierdzona.

## Nagranie pojedynku

Uruchom Gothic II w izolowanym testbedzie, załaduj sterowalny zapis i ustaw bohatera oraz przeciwnika w bezpiecznej pozycji. Skrypt przed rozpoczęciem sprawdza `game_running`, `player_ready` i `normal_control_likely_available`; odrzuci menu główne, ekran ładowania lub inny stan bez normalnego sterowania. Samo `world_ready=true` nie wystarcza. Jeśli `game_state` nadal zgłasza `dialogue` lub `player_movement_locked`, nawet gdy tekst rozmowy nie jest widoczny, nie omijaj kontroli — zakończ rozmowę albo wczytaj inny sterowalny zapis i ponów próbę. Przy odmowie skrypt dołącza szczegółowe flagi `dialogue_state`, jeśli zapytanie jest dostępne. Skrypt wymaga interaktywnego okna PowerShell, ponieważ Enter zatrzymuje sesję. Z katalogu projektu uruchom:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\client\powershell\Record-HumanCombat.ps1 -GameRoot '.\build\testbed' -OutputPath '.\build\testbed\human-combat-01.jsonl'
```

Po komunikacie o rozpoczęciu nagrywania wróć do gry i stocz pojedynek normalnie. Wróć do okna PowerShell i naciśnij Enter, aby zatrzymać zapis. Skrypt zatrzymuje rejestrowanie zdarzeń, odczytuje pozostałe wpisy z bufora i zamyka plik JSONL. Nie uruchamiaj równolegle drugiego rejestratora zdarzeń.

Po nagraniu wyeksportuj próbki do CSV:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\client\powershell\Analyze-HumanCombatTrace.ps1 -TracePath '.\build\testbed\human-combat-01.jsonl' -CsvPath '.\build\testbed\human-combat-01.csv'
```

Główny eksport CSV zawiera znaczniki czasu QPC, odstęp między odczytem wejścia a zapisem próbki, logiczne wejścia, pozycje i kierunki, surowe identyfikatory fight move, nazwy aktywnych animacji, pełne dane kanałów animacji (`channel`, `frame`, `frame_count`, `fading_out`) w kolumnach JSON, dystans, stany walki, zmiany HP pomiędzy próbkami, źródło wyboru celu, relacje wrogości i migawkową ocenę `player_can_parade_target`. Wartości liczbowe są zapisywane z kropką dziesiętną, aby przecinek pozostał jednoznacznym separatorem kolumn również w systemie z polskimi ustawieniami regionalnymi. Starsze ślady bez tych pól pozostawiają odpowiadające im kolumny puste. Gdy nagranie zawiera takie zdarzenia, analizator tworzy obok `*.combat-events.csv` z dokładnymi czasami zdarzeń `combat.damage_resolved`, parowania, bloku oraz obrażeń lub śmierci bohatera. Dla każdego zdarzenia dopasowuje próbkę sprzed niego do pól `preceding_trace_event_id`, `preceding_trace_age_ms` i `preceding_trace_sample_json`, jeżeli znajduje się w odległości do 250 ms. Gdy dostępna, dołącza też najbliższą następną próbkę do pól `following_trace_event_id`, `following_trace_age_ms` i `following_trace_sample_json`. Pełne rekordy wejść, animacji i stanu silnika po obu stronach zdarzenia pozwalają odtworzyć ich kolejność, ale nie stanowią interpolacji ani dowodu przyczynowości. To wyłącznie zgranie czasowe, nie dowód, że to wejście spowodowało trafienie lub obronę. Dla `combat.damage_resolved` eksport rozdziela też na kolumny atakującego, ofiarę, utratę HP, broń, stany walki i obrony, ocenę `CanParade` oraz dystans. Gdy istnieje próbka śladu z maksymalnie 250 ms przed zdarzeniem, dodaje do niej logiczne stany wejść gracza, źródło celu i migawkową ocenę `CanParade`; pełne `details_json` pozostaje zachowane. Wiersz z brakiem końcowego raportu lub `overflow_detected=true` nie jest kompletnym zapisem.

Podsumowanie analizatora podaje też liczbę próbek z wejściem ataku, parowania i strafingu, próbek ze zmianą HP, liczbę celów oraz różne obserwowane fight move. Osobna tabela rozbija te liczniki na każdy identyfikator celu i podaje jego początkowe HP, HP w ostatniej próbce, próbki stanu śmierci/nieprzytomności, źródła wyboru, relacje wrogości i liczbę próbek `CanParade` true/false/unknown. Dla starszych śladów bez pól `target_selection` lub `player_can_parade_target` wynik pozostaje nieznany, a nie `false`. `observed_span_seconds` opisuje zakres czasowy próbek danego celu, nie czas pojedynku. Kandydat `73A64CE2` pomija powtarzające się próbki tego samego martwego lub nieprzytomnego celu po zapisaniu przejścia do tego stanu; starsze DLL mogą nadal je emitować. Ostrzeżenie o braku utraty HP nie dyskwalifikuje pojedynku: ciosy mogły nie trafić albo zostać obronione. Traktuj te liczniki jako wskazówki do oceny kompletności śladu, nie jako ocenę skuteczności gracza.

## Sprawdzenie nagrania

Plik jest JSON Lines: każdy wiersz to rekord `start`, `event`, `stop` albo `summary`. Przed analizą sprawdź:

1. `start.response.combat_trace_enabled` ma wartość `true`.
2. `summary.combat_trace_samples` jest większe od zera, a `summary.overflow_detected` ma wartość `false`.
3. Próbki `combat.human_trace` obejmują cały pojedynek, zawierają przejścia wejścia i stanu silnika oraz mają stabilne identyfikatory bohatera i celu.
4. Zmiany HP i pozycji odpowiadają temu, co było widoczne w grze. Nie traktuj pojedynczej próbki wejścia jako dowodu, że silnik wykonał daną akcję.

Zachowuj nagrania i zrzuty ekranu wyłącznie w lokalnym testbedzie lub katalogu badań. Przed wykorzystaniem śladu do projektowania kontrolera dopasuj próbki do widocznych animacji i zdarzeń obrażeń; oznacz niejednoznaczne fragmenty zamiast wyciągać z nich reguły.
