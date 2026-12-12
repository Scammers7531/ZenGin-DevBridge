🇵🇱 Polski | [🇬🇧 English](AGENT-QUICKSTART.en.md)

# Szybki start dla agenta AI (niezależny od dostawcy)

Dla dowolnego agenta (LLM, skrypt, człowiek), który ma sterować DevBridge. Nie wymaga żadnego konkretnego modelu ani usługi sieciowej. Protokół: pliki JSON w katalogu `ZenGinDevBridge\` w katalogu głównym gry, protokół 1.

## 1. Odkrywanie możliwości (bez zmiany stanu gry)

1. `Query-DevBridge.ps1 -Command ping` – `ok`, `plugin_version`, `config_valid`, `config_warnings`, `capabilities.read_only.<cmd>` i `capabilities.mutating.<cmd>` (wartość `true` = polecenie dozwolone w tej konfiguracji).
2. `docs/api-commands.json` – katalog 82 poleceń (tryb: read-only / mutating, opis).
3. `docs/api-command-params.json` – parametry poleceń (wygenerowane; zakresy `bounded_int` dokładne, typy pozostałych heurystyczne).
4. `docs/schemas/request-envelope.schema.json` i `response-envelope.schema.json` – koperty.
5. `docs/API.md` – pełny opis; `tests/runtime/catalog.json` – gotowe scenariusze.

## 2. Zasady bezpiecznej pracy

- Zaczynaj od poleceń tylko do odczytu. Polecenia zmieniające stan (`player_*`, `combat_*`, `vob_interact`, `test_setup`, `script_trace`, `save_*`, `menu_*`, `scenario_start`…) są domyślnie wyłączone; włącza je człowiek w `ZenGinDevBridge.config.json`. Agent nie zmienia konfiguracji.
- Przed użyciem polecenia sprawdź `capabilities`. Odpowiedź `capability_disabled` oznacza brak zgody, nie błąd do obejścia.
- Jedno żądanie naraz. Nie zakładaj, że `ok:true` znaczy „zadziałało w grze”: zweryfikuj stan (`player_state`, `inventory_list`, `combat_status`).
- Po każdej serii zmieniającej stan: `combat_cancel`, `test_setup` `restore`, `script_trace` `stop`.
- Nigdy nie modyfikuj instalacji produkcyjnych ani projektu GO3 DEV. Używaj tylko izolowanego testbedu (`docs/LOCAL-VALIDATION-PLAN.md`).

## 3. Błędy

Odpowiedź błędu ma `ok:false`, `error_code`, `error` (czytelny tekst). Wspólne kody: `invalid_request`, `unknown_command`, `timeout`, `protocol_version_unsupported`, `request_cancelled`, `operation_busy`; polecenia mają też własne (np. `capability_disabled`, `world_changed`, `world_not_ready`, `game_state_blocked`, `monitor_failed`). Zalecenia: `operation_busy` – poczekaj i ponów; `timeout` – sprawdź czy gra działa i jest świat (`game_state`); `invalid_request` – popraw parametry wg `api-command-params.json`; nie ponawiaj w pętli polecenia zmieniającego stan bez sprawdzenia stanu. Żądania >65536 B klient odrzuca; plik uszkodzony po stronie wtyczki nie dostaje odpowiedzi (zobacz `diagnostics.jsonl`).

## 4. Kontrola rozmiaru odpowiedzi

Polecenia listujące mają limity (`limit`, `max_results`, `max_samples`, `budget_ms` – zakresy w `api-command-params.json`). Zaczynaj od małych wartości, używaj `partial`/`budget_exhausted`/kursora do wznawiania. Wartości domyślne się nie zmieniają, żeby nie łamać zgodności.

## 5. Typowy przebieg

1. `ping` → sprawdź `config_valid` i `capabilities`.
2. `game_state` → czy jest świat.
3. Odczyty: `player_state`, `npc_search`, `waypoint_search`, `waynet_route` (planowanie bez ruchu).
4. Gotowe scenariusze: `Invoke-DevBridgeLocalValidation.ps1 -Profile readonly` (patrz [LOCAL-VALIDATION-PLAN.md](LOCAL-VALIDATION-PLAN.md)).
5. Raportuj z dowodami (surowy JSON), statusy PASS/FAIL/BLOCKED/SKIPPED/PARTIAL/AMBIGUOUS/NOT RUN; nic nie jest „PASS” bez uruchomienia w grze.
