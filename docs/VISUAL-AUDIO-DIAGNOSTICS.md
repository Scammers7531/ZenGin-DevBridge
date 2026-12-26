[🇵🇱 Polski](VISUAL-AUDIO-DIAGNOSTICS.md) | [🇬🇧 English](VISUAL-AUDIO-DIAGNOSTICS.en.md)

# Diagnostyka obrazu, dźwięku i zasobów

Rozszerzenia v0.7.0 działają na wątku gry i służą do odczytu. Nie ładują zasobów na potrzeby diagnostyki, nie uruchamiają dźwięków ani nie zmieniają renderowania. Wynik opisuje stan dostępny w chwili odczytu.

## Responsywność

`Get-DevBridgeRuntimeHealth.ps1` odczytuje lokalny stan okna, IPC i migawkę aktywności pluginu bez wywoływania funkcji ZenGin. Migawka zawiera wiek ostatniego wejścia do hooka renderowania, obsługi menu i początku oraz końca pompy, a także aktywność pracowników plikowych. Odczyty są chwilowe i mogą się zmienić między polami. Brak migawki oznacza stan nieznany. Aktywna pompa nie dowodzi, że silnik jest zawieszony. Stan zajętości silnika pozostaje nieznany. Klient nie wysyła ponownie mutacji o nieznanym wyniku.

## Odczyty

| Komenda | Zakres |
| --- | --- |
| `visual_diagnostics` | `inspect` odczytuje wizualizację, granice, transformację, dostępne dane modelu, animacji i materiałów. `scan` obsługuje ograniczenia liczby wyników, czasu i obszaru. |
| `resource_diagnostics` | Sprawdza do 16 logicznych nazw zasobów przez VDFS. Nie potwierdza zawartości ani użycia zasobu. |
| `audio_diagnostics` | Odczytuje ograniczoną listę aktywnych dźwięków backendu Miles i stan motywu oraz strefy muzycznej. Słyszalność pozostaje niepotwierdzona. |
| `monitor` | `target_type: visual` obserwuje nazwany VOb, `audio` obserwuje dźwięki i muzykę, a `resource` sprawdza wskazane nazwy. Zmiany trafiają do ograniczonego bufora zdarzeń. |

```powershell
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command visual_diagnostics -PayloadJson '{"mode":"inspect","name":"PC_HERO","animation_name":"S_WALK","trace_occlusion":true}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command resource_diagnostics -PayloadJson '{"names":["HUMANS.MDS","HUMANS.MDL"]}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command audio_diagnostics -PayloadJson '{"limit":16}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command monitor -PayloadJson '{"action":"start","target_type":"audio","duration_ms":5000,"interval_ms":250,"max_changes":20}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command monitor -PayloadJson '{"action":"read"}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command monitor -PayloadJson '{"action":"stop"}'
```

`animation_name` sprawdza animację w załadowanych prototypach. `animation_details` podaje klatkę, ID, warstwę i dane kanału. Dostępność w prototypie i aktywny kanał to różne obserwacje. `expected_visual`, `expected_animation`, `expected_effect` i `expected_center_in_viewport` dodają ocenę oczekiwań wraz z rodzajem dowodu. `expected_sound` działa w `audio_diagnostics`.

Przykładowe sekwencje znajdują się w `tests/sequences/visual-audio-readonly.json` i `visual-audio-observe.json`. Druga wymaga izolowanego, sterowalnego świata i jawnego zezwolenia na ruch. Zestaw `visual-audio-observe-suite.json` można uruchomić z potwierdzonym przywracaniem zapisu bazowego zgodnie z [przewodnikiem automatyzacji](AUTOMATED-TESTING.md).

Sekwencja `visual-audio-negative.json` celowo sprawdza fałszywe oczekiwanie. Przy dostępnej diagnostyce jej wynik powinien być `FAIL` z błędem asercji. Pozwala sprawdzić klasyfikację nieudanego testu.

## Interpretacja i koszty

Istnienie zasobu w VDFS nie dowodzi jego poprawności, załadowania ani użycia. Nazwy muszą być prostymi nazwami plików z obsługiwanym rozszerzeniem. Ścieżki, symbole wieloznaczne i nazwy urządzeń są odrzucane.

Projekcja środka obiektu określa położenie względem obrazu kamery. Odczyt podaje pozycję i kierunek kamery, odległość oraz próbki narożników granic. Narożniki nie rozstrzygają widoczności całego obiektu. Opcjonalny `trace_occlusion` sprawdza promień do środka względem geometrii statycznej. `last_time_drawn_raw` jest surową wartością silnika. `actually_visible` pozostaje null. Zrzut ekranu może dostarczyć dodatkowego dowodu.

Obserwacja dźwięku oznacza wpis na liście backendu Miles. Brak wpisu nie dowodzi braku odtwarzania. Wywołanie, aktywny stan i słyszalność są odrębnymi etapami. Próbkowanie może pominąć krótkie zdarzenia. Zdarzenia `audio.sound_observed_started` i `audio.sound_observed_ended` opisują zmiany obserwowanej listy, a nie potwierdzone wyjście audio.

Pole `music.playing` zawiera surowy wynik `zCMusicTheme::IsActive()` dla motywu zwróconego przez `GetActiveTheme()`. Wynik `false` może wystąpić przy rozpoznanym motywie i nie rozstrzyga, czy muzyka jest słyszalna. `null` oznacza brak dostępnego motywu. Zmiana motywu i strefy jest osobną obserwacją.

Monitor wizualny przyjmuje nazwę `target` lub bieżący `target_vob_id`. Zdarzenia `visual.effect_observed_started` i `visual.effect_observed_ended` opisują zmiany próbek. Zniknięcie uchwytu nie dowodzi przyczyny zakończenia efektu. `source_vob_id` dźwięku jest dostępny, jeśli źródło ma już zarejestrowany uchwyt.

Monitor z `action:start` działa w tle maksymalnie 30 s. Obraz i audio mają odstęp co najmniej 250 ms, a zasoby co najmniej 1000 ms. Bufor zmian ma najwyżej 64 wpisy. `action:read` odczytuje zmiany, a `action:stop` zatrzymuje obserwację. `exists_virtual` i `exists_physical` opisują osobne wyniki VDFS. Brak danych o źródle konkretnego archiwum pozostaje null. Skan ma limity `max_scanned`, `limit`, `budget_ms` i `cursor`. Początkowa enumeracja VObów przez silnik jest synchroniczna i nie podlega przerwaniu przez budżet. `budget_ms` ogranicza więc tylko analizę obiektów, a czas enumeracji podaje osobno `enumeration_ms`. Używaj `center` i `radius`, aby ograniczyć analizę obiektów. Kosztowną diagnostykę uruchamiaj tylko na czas potrzebnego pomiaru.
