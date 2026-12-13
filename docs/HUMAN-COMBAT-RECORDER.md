🇵🇱 Polski | [🇬🇧 English](HUMAN-COMBAT-RECORDER.en.md)

# Rejestrator walki prowadzonej przez człowieka

Rejestrator zapisuje obserwacje walki sterowanej normalnie przez gracza. Zapis może posłużyć do porównania kolejności wejść, animacji i reakcji silnika podczas późniejszego strojenia kontrolera. Nie steruje postacią ani nie zmienia stanu gry.

## Wymagania i ograniczenia

- Gra musi działać z pluginem DevBridge, a lokalna konfiguracja musi wskazywać właściwy katalog wymiany IPC.
- Nagrywanie jest jawne i uruchamiane przez `events_start` z `combat_trace:true`. Bufor zdarzeń jest ograniczony; przepełnienie oznacza utratę wcześniejszych próbek.
- Hook odczytuje logiczne stany akcji `zCInput` w `oCAIHuman::DoAI`. Nie zapisuje fizycznego klawisza ani surowego wejścia urządzenia.
- Próbki powstają, gdy bohater ma wybranego wroga lub wrogiego celu w fokusie. Próbkowany jest jeden aktualny cel.
- Rejestrator pomija klatki, w których DevBridge wykonuje własne sterowanie. Próbka łączy wejście odczytane przed AI silnika ze stanem postaci odczytanym po jego wykonaniu.
- Zdarzenia zawierają pozycje, kierunek, dystans, HP, stan walki i obrony, tryb broni, aktywne animacje i logiczne wejścia. Krótsze stany wejść między wywołaniami AI mogą nie zostać uchwycone.
- Śledzenie jest eksperymentalne i wymaga sprawdzenia na DLL uruchomionej w testbedzie. Sam zapis zdarzeń nie dowodzi poprawności odczytu każdego stanu ani skuteczności późniejszej taktyki.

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

Główny eksport CSV zawiera znaczniki czasu QPC, odstęp między odczytem wejścia a zapisem próbki, logiczne wejścia, pozycje i kierunki, surowe identyfikatory fight move, nazwy aktywnych animacji, dystans, stany walki oraz zmiany HP pomiędzy próbkami. Gdy nagranie zawiera takie zdarzenia, analizator tworzy obok `*.combat-events.csv` z dokładnymi czasami zdarzeń `combat.damage_resolved`, parowania, bloku oraz obrażeń lub śmierci bohatera. Dla każdego zdarzenia dopasowuje najbliższą wcześniejszą próbkę śladu oddaloną najwyżej o 250 ms i zapisuje jej wejście, fight move, HP oraz dystans. To wyłącznie zgranie czasowe, nie dowód, że to wejście spowodowało trafienie lub obronę. Wiersz z brakiem końcowego raportu lub `overflow_detected=true` nie jest kompletnym zapisem.

## Sprawdzenie nagrania

Plik jest JSON Lines: każdy wiersz to rekord `start`, `event`, `stop` albo `summary`. Przed analizą sprawdź:

1. `start.response.combat_trace_enabled` ma wartość `true`.
2. `summary.combat_trace_samples` jest większe od zera, a `summary.overflow_detected` ma wartość `false`.
3. Próbki `combat.human_trace` obejmują cały pojedynek, zawierają przejścia wejścia i stanu silnika oraz mają stabilne identyfikatory bohatera i celu.
4. Zmiany HP i pozycji odpowiadają temu, co było widoczne w grze. Nie traktuj pojedynczej próbki wejścia jako dowodu, że silnik wykonał daną akcję.

Zachowuj nagrania i zrzuty ekranu wyłącznie w lokalnym testbedzie lub katalogu badań. Przed wykorzystaniem śladu do projektowania kontrolera dopasuj próbki do widocznych animacji i zdarzeń obrażeń; oznacz niejednoznaczne fragmenty zamiast wyciągać z nich reguły.
