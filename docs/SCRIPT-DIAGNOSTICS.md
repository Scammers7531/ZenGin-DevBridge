[🇵🇱 Polski](SCRIPT-DIAGNOSTICS.md) | [🇬🇧 English](SCRIPT-DIAGNOSTICS.en.md)

# Diagnostyka skryptów i fabuły

`daedalus_search` zwraca metadane, a `daedalus_read` odczytuje obsługiwane wartości globalne i elementy tablic. Dane zależne od aktywnej instancji pozostają metadanymi. Brak symbolu lub błędny indeks zwraca błąd. Odczyt warunku dialogu podaje nazwę funkcji bez jej wykonania.

## Obserwacja

Przykłady to treści żądań JSON. Zastąp nazwy symboli i NPC nazwami ze swojego moda. `monitor` bez pola `action` zachowuje działanie blokujące. Wariant z `action` umożliwia wysyłanie kolejnych żądań podczas obserwacji. Jednocześnie działa jeden monitor tła.

```json
{"command":"monitor","action":"start","target_type":"daedalus","symbols":[{"symbol":"MY_QUEST_STATE","index":0}],"duration_ms":30000,"interval_ms":500,"max_changes":64}
```

```json
{"command":"monitor","action":"start","target_type":"npc","target":"NPC_VOB_NAME","duration_ms":30000}
```

```json
{"command":"monitor","action":"start","target_type":"journal","duration_ms":30000,"interval_ms":1000,"max_changes":16}
```

Wybierz jeden z powyższych monitorów. `status` podaje liczniki, `read` zwraca ostatnią próbkę i zmiany, a `stop` zatrzymuje obserwację i zwraca wyniki. Próbkowanie trwa maksymalnie 300 s, w odstępach co najmniej 250 ms. Monitor zapisuje do 128 zmian. Zmiany między próbkami mogą zostać pominięte. Zmiana świata lub wczytanie zapisu zatrzymuje obserwację.

Monitor dziennika próbkuje nie częściej niż raz na sekundę i przechowuje do 16 zmian. Obejmuje do 64 tematów, 32 wpisów na temat i 256 wpisów łącznie. Pole `truncated` sygnalizuje ograniczenie próbki. Zmiany emitują `world.journal_state_transition`, gdy rejestrowanie zdarzeń jest włączone.

```json
{"command":"monitor","action":"read"}
```

## Śledzenie funkcji

`script_trace` wymaga lokalnego `allow_script_tracing:true` i jest domyślnie wyłączone. Hook wewnątrz `zCParser::DoStack` rejestruje wejścia do interpretera i powroty z niego. Istnieje tylko podczas śledzenia: powstaje przy `start`, a znika przy `stop`, po limicie, zmianie świata i wczytaniu zapisu. Nie zmienia początku funkcji ani układu stosu, od których zależą biblioteki skryptowe Ikarus i LeGo. Nazwy są mapowane z pozycji stosu parsera. Nie każdy wewnętrzny skok musi przechodzić przez hook. Stos opisuje zaobserwowane zagnieżdżenia. Sprawdź `active` po `start`, ponieważ indeksowanie trwa kilka klatek. Limit wywołań obejmuje również wywołania spoza filtra.

```json
{"command":"script_trace","action":"start","prefixes":["MY_QUEST_"],"max_duration_ms":30000,"max_calls":10000,"record_recent":true}
```

```json
{"command":"script_trace","action":"read","limit":16}
```

```json
{"command":"script_trace","action":"stop"}
```

Można użyć `functions`, `prefixes` i `tracepoints`. Zastąp przykładowy prefiks nazwą z moda. Filtr obejmujący ponad 4096 pozycji kończy przygotowanie z `filter_limit`; użyj węższego prefiksu lub nazw z `npc_inspect`. Bufory mają limity, a odpowiedź podaje liczniki utraconych funkcji i trafień. Wyniki nie przypisują funkcji do NPC bez dowodu.

`recent_calls` przechowuje ostatnie 256 zakończonych, wybranych wywołań w kolejności zakończenia. Znacznik czasu wskazuje wejście. Nadpisanie tego bufora nie ma osobnego licznika. `dropped_functions` zlicza pominięte wywołania funkcji, których nie można już dodać do tabeli, a `dropped_hits` pominięte trafienia ponad limit 32. Hook może zwrócić `limit_or_world_changed` dla upływu czasu, limitu wywołań lub zmiany świata. Sam kod nie rozróżnia przyczyn.

## Dialog, dziennik i świat

`npc_inspect` z `include_dialogue_infos:true` zwraca metadane informacji, nazwy warunków i funkcji, flagi oraz stan `told`. `conditions_evaluated:false` oznacza, że dostępność dialogu nie została obliczona. Użyj `dialogue_choices` do odczytu aktualnych opcji. `journal_read` odczytuje dziennik, a podczas aktywnego `events_start` porównuje kolejne odczyty tej samej strony. Zdarzenia dziennika są próbkowane przy odczycie.

`visual_diagnostics` udostępnia odczyt obiektu lub ograniczony skan. Ustalenia są wskazówkami do sprawdzenia w grze, bez automatycznych napraw. Skan ma limity czasu i liczby przetworzonych obiektów, lecz pobranie listy obiektów przez silnik może potrwać dłużej. Użyj `next_cursor` do kontynuacji.

```json
{"command":"visual_diagnostics","mode":"inspect","name":"PC_HERO"}
```

`elapsed_ms` i `budget_ms` dotyczą pętli analizy po zebraniu listy obiektów. Całe żądanie może trwać dłużej, także przy małym budżecie. Pomiar kosztu hooka obejmuje również zebranie listy i przygotowanie wyniku.

## Przebieg badania zadania

1. Zapisz lokalnie wynik `journal_read`, `daedalus_read` i `inventory_list`.
2. Uruchom `events_start`, monitor symboli oraz `script_trace`. Obserwację NPC wykonaj osobno lub odczytuj `npc_inspect`.
3. Przejdź do NPC przez `player_navigate`, rozpocznij `npc_interact`, odczytaj `dialogue_choices` i wybierz właściwą opcję przez `dialogue_select`.
4. Odczytaj `script_trace`, `monitor`, `events_read` i ponownie dziennik, zmienne i ekwipunek. Porównaj stan przed działaniem i po nim.
5. Zatrzymaj śledzenie, monitor i zdarzenia również po błędzie. W raporcie oddziel obserwacje od hipotez. Zbieżność czasowa nie dowodzi przyczyny.

Do porównania stanu można użyć `tests/New-DevBridgeStateSnapshot.ps1` i `tests/Compare-DevBridgeSnapshots.ps1`. Zapisuj wyniki lokalnie. Sterowanie wymaga odpowiednich uprawnień i izolowanego testbedu.

## Przykład uruchomienia

```powershell
$action = {
    param($query)
    & $query 'player_navigate' @{vob_id='CURRENT_NPC_VOB_ID';mode='auto'}
    & $query 'npc_interact' @{vob_id='CURRENT_NPC_VOB_ID'}
    Start-Sleep -Seconds 3
    & $query 'dialogue_choices'
}
./client/powershell/Invoke-DevBridgeStoryDiagnostics.ps1 `
    -GameRoot ./build/testbed -Symbols @('MY_QUEST_STATE') `
    -OutputPath ./build/story-report.json -Action $action -Trace
```

Podaj aktualny uchwyt NPC i symbol moda. Skrypt zapisuje lokalny raport oraz zatrzymuje uruchomione przez siebie obserwacje. Przykład odczytuje pierwszą stronę dziennika i ekwipunku. Sterowanie wymaga uprawnień, a sesja powinna należeć wyłącznie do wywołującego.
