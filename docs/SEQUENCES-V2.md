[🇵🇱 Polski](SEQUENCES-V2.md) | [🇬🇧 English](SEQUENCES-V2.en.md)

# Sekwencje testowe v2

Runner `client/powershell/Invoke-DevBridgeTestSequence.ps1` obsługuje `sequence_version: 1` bez zmian oraz `sequence_version: 2` z poniższymi rozszerzeniami. Wszystkie limity są twarde i walidowane przed uruchomieniem. Status: IMPLEMENTED, INTEGRATED, CI PASS (testy `tests/Invoke-SequenceV2Tests.ps1` z klientem mock); zachowanie z prawdziwym pluginem wymaga RUNTIME REQUIRED.

## Parametry

`"parameters": {"limit": 5, "who": "goblin"}` (do 32 skalarów). W `payload`, `assertions`, `run_if`, `wait_for` i `expect_error_code` działa `"${limit}"` (cały napis zachowuje typ, napis osadzony jest wstawiany jako tekst). Parametrów nie wolno używać w `id` ani `command` kroku. Nadpisanie: `-ParametersJson '{"limit":9}'`; nieznane nazwy są odrzucane, typ nadpisania musi pasować do typu wartości domyślnej.

## Powtarzanie i agregacja

`"repeat": {"count": 5, "stop_on_failure": true}` (1 do 20) uruchamia całą sekwencję wielokrotnie. Raport ma `iterations`, `aggregate` (`pass_rate`, statystyki czasu dla kroków, `flaky_steps`) oraz `steps` z ostatniej iteracji, więc `Compare-DevBridgeSequenceResults.ps1` nadal działa. Wyniki niedeterministyczne silnika są jawnie widoczne jako kroki niestabilne, nie są uśredniane do „PASS”.

## Warunki

`run_if` obsługuje `equals`, `not_equals`, `greater_than`, `less_than`, `contains`, `exists`, `truthy` oraz `all`/`any` (do 8 warunków, zagnieżdżenie do 2 poziomów).

## Sprzątanie

`"cleanup_steps"` (do 16) wykonują się po krokach głównych także po błędzie (nie po anulowaniu), osobno raportowane w `cleanup`. Błąd sprzątania zmienia wynik z PASS na FAIL, aby nie ukryć pozostawionej fixtury. Typowe użycie: `test_setup` z `action:"restore"`.

## Rodzaje błędów i wynik niejednoznaczny

Każdy krok ma `failure_kind`: `none`, `plugin` (plugin odrzucił żądanie), `client`, `transport` (brak odpowiedzi), `mechanic` (asercja lub warunek testowanej mechaniki), `unavailable`, `cancelled`, `timeout`. Raport zawiera zliczenia w `failure_kinds`. Komenda zmieniająca stan bez wiarygodnej odpowiedzi ma status `AMBIGUOUS`: nigdy nie jest ponawiana, sekwencja się zatrzymuje (sprzątanie nadal działa), a wynik ogólny to `AMBIGUOUS`.

## Checkpointy

`-CheckpointPath plik.json` zapisuje atomowo stan po każdym kroku (z SHA-256 pliku sekwencji i odpowiedziami potrzebnymi do `$ref`). `-Resume` kontynuuje po ostatnim kroku ze statusem PASS, tylko gdy SHA-256 się zgadza. Wznowienie jest odrzucane, jeśli krok zmieniający stan zakończył się czymkolwiek poza PASS, bo jego skutek w grze jest nieznany. Checkpointów nie łączy się z `repeat`.

## Raport czytelny dla człowieka

`-SummaryPath raport.md` zapisuje podsumowanie w Markdown (status, rodzaje błędów, tabela kroków, sprzątanie, kroki niestabilne).

## Przykłady

`tests/sequences/v2-*.json`: powtarzana diagnostyka, parametryzowana inspekcja NPC, walka z fixturą i sprzątaniem, nawigacja z trasą śledzoną przez wtyczkę.
