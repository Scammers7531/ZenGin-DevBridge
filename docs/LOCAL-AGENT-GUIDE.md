[🇵🇱 Polski](LOCAL-AGENT-GUIDE.md) | [🇬🇧 English](LOCAL-AGENT-GUIDE.en.md)

# Instrukcja dla lokalnego agenta weryfikującego w Gothic II

> **Aktualna kolejność prac:** [LOCAL-VALIDATION-PLAN.md](LOCAL-VALIDATION-PLAN.md) (fazy 1–7, runner wzorcowy, wdrożenie do testbedu, wycofanie), [AGENT-QUICKSTART.md](AGENT-QUICKSTART.md), [CLOUD-FINAL-HANDOVER.md](CLOUD-FINAL-HANDOVER.md). Poniższa instrukcja zostaje jako opis ręcznej ścieżki.

Cel: sprawdzić w prawdziwej grze to, co w chmurze jest tylko skompilowane i przetestowane jednostkowo. Kandydat NIE jest wydaniem stabilnym; nie twórz tagów ani wydań, nie zmieniaj `main`.

## 1. Przygotowanie

1. Pobierz artefakt dev z GitHub Actions (job `windows-x86-dll`, artefakt `ZenGinDevBridge-dev-<sha>`). Plik `BUILD-INFO.txt` zawiera SHA-256 DLL i SHA commita źródłowego. Policz `Get-FileHash` lokalnie i porównaj; niezgodność kończy procedurę.
2. Użyj izolowanej kopii Gothica II NK (osobny katalog, osobny slot zapisu). Nie testuj na jedynej kopii zapisów.
3. Skopiuj DLL do `System\Autorun\`. Utwórz `ZenGinDevBridge.config.json` w katalogu głównym gry. Dla pełnej macierzy:
   ```json
   {"config_version":1,"allow_player_control":true,"allow_combat_control":true,"allow_world_interactions":true,
    "allow_dialogue_control":true,"allow_test_setup":true,"allow_script_tracing":true,
    "test_setup_symbols":["<lista zmiennych Daedalus do testów>"]}
   ```
   Uprawnienia modyfikujące są domyślnie wyłączone; włączaj tylko to, czego wymaga wiersz macierzy.
4. Uruchom grę, wczytaj świat i wywołaj `Query-DevBridge.ps1 -Command ping`. Sprawdź: `ok:true`, `plugin_version`, `config_valid:true`, brak `config_warnings`, `capabilities` zgodne z `docs/api-commands.json`.

## 2. Kolejność testów

1. Regresja i zgodność: scenariusze RT-01…RT-08 z [V1.0.0-CLOUD-READINESS.md](V1.0.0-CLOUD-READINESS.md), potem RT-V*.
2. Macierz rozszerzona: [RUNTIME-MATRIX-COMPLETION.md](RUNTIME-MATRIX-COMPLETION.md) (RT-C-01…40).
3. Sekwencje: `tests/sequences/*.json` przez `client/powershell/Invoke-DevBridgeTestSequence.ps1` (v2: `-ParametersJson`, `-CheckpointPath`, `-SummaryPath`).
4. Porównanie buildów: `tests/Compare-DevBridgeSequenceResults.ps1`.
5. Pomiar opóźnień: `client/powershell/Measure-DevBridgeLatency.ps1 -Count 50`; wydajność gry: `monitor` z `target_type:"performance"`.

## 3. Zasady

- Jedno żądanie naraz; pliki wymiany w `ZenGinDevBridge\`. Po awarii gry usuń stare `request.json`/`response.json` przed kolejnym uruchomieniem.
- Nie wysyłaj do repozytorium plików gry, zapisów ani prywatnych modów. Wklejaj tylko surowe odpowiedzi JSON i logi bridge.
- Po każdym wierszu macierzy zapisz: ID, `PASS`/`FAIL`/`INCONCLUSIVE`, odpowiedź, wersję DLL (SHA-256), datę. Niepowodzenie opisz: oczekiwane vs rzeczywiste, kroki odtworzenia.
- Nie oznaczaj funkcji jako działającej na podstawie samego `ok:true`; porównaj z obserwacją gry (obraz, stan ekwipunku, HP). Wyniki z `inference` w telemetrii i analizie zachowania traktuj jako heurystyki.
- `test_setup` i `script_trace` zmieniają stan lub dodają hook: używaj tylko w kopii testowej, po zakończeniu wywołaj `test_setup restore` i `script_trace stop`.

## 4. Raport

Szablon: tabela `ID | wynik | uwagi | dowód (plik JSON)`, sekcja „Rozbieżności z dokumentacją”, sekcja „Nowe błędy”. Następnie zaktualizuj status w `docs/COMPLETION-STATUS.md` z etykietami RUNTIME PASS/FAIL. Wersję stabilną v1.0.0 ogłasza dopiero właściciel po przeglądzie raportu.

## 5. Diagnostyka problemów

- Brak odpowiedzi: sprawdź `diagnostics.jsonl` w katalogu wymiany (`malformed_request`, `request_too_large`, `invalid_request_identity`).
- `capability_disabled`: brak flagi w configu lub błąd walidacji (`config_error` w `ping`).
- `config_warnings`: literówka w kluczu configu.
- Podejrzenie narzutu: porównaj `performance` z i bez uruchomionego `script_trace`.
