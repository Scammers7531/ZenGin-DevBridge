[🇵🇱 Polski](RUNTIME-MATRIX-COMPLETION.md) | [🇬🇧 English](RUNTIME-MATRIX-COMPLETION.en.md)

# Rozszerzona macierz testów w Gothicu (v1.0.0-completion)

Uzupełnia 27 scenariuszy z [V1.0.0-CLOUD-READINESS.md](V1.0.0-CLOUD-READINESS.md). Żaden scenariusz poniżej nie został uruchomiony w grze: kompilacja i testy jednostkowe nie dowodzą zachowania w silniku. Lokalny agent oznacza każdy wiersz `PASS`, `FAIL` lub `INCONCLUSIVE` i dołącza surowe odpowiedzi JSON.

Wymagana konfiguracja: `allow_player_control`, `allow_combat_control`, `allow_test_setup`, `allow_script_tracing` ustawione na `true` tylko w izolowanej instalacji testowej; `test_setup_symbols` z jawnie wypisanymi zmiennymi.

| ID | Scenariusz | Oczekiwany wynik | Uwagi |
|---|---|---|---|
| RT-C-01 | `ping` z literówką w configu (`allow_player_contol`) | `config_warnings[0].suggestion == "allow_player_control"`, `config_valid:true` | Stage H |
| RT-C-02 | `monitor` `target_type:"performance"` 5 s w spokojnej scenie | `performance.frames_observed` > 0, `frame_time_ms.p50` > 0, `working_set_bytes.max` > 0 | Czy `frameTimeFloat` jest w ms (porównaj z FPS w grze). |
| RT-C-03 | To samo podczas walki | p95 klatki nie spada o rząd wielkości względem RT-C-02 bez przyczyny | Koszt monitora: powtórz bez monitora i porównaj ręcznie. |
| RT-C-04 | `monitor` NPC na warcie (`target_type:"npc"`, 10 s) | `behavior_analysis.classification` `stationary_state_unchanged` lub `stationary_state_changing`, finding z `inference` | Ruch lub bezruch zgodny z obserwacją wzrokową. |
| RT-C-05 | `monitor` NPC idącego rutyną | `moving`, `path_length` > 0 | |
| RT-C-06 | `script_trace` `start` z `tracepoints:["ZS_ASSESSPLAYER"]` (nazwa istniejącej funkcji) | `status` pokazuje `active:true`, po 10 s `read` ma `calls` > 0 dla funkcji wywoływanej w scenie | Kluczowe: czy argument `DoStack` to offset symbolu (założenie R). Jeśli nazwy się nie zgadzają: `INCONCLUSIVE` i raport argumentu. |
| RT-C-07 | `script_trace` przy `allow_script_tracing:false` | `capability_disabled` | |
| RT-C-08 | `script_trace` `stop` i brak narzutu po zatrzymaniu | hook nie zbiera statystyk (`read` zamrożone) | |
| RT-C-09 | `test_setup` `set_daedalus_int` poza listą `test_setup_symbols` | `capability_disabled` lub `invalid_request`, wartość bez zmiany | |
| RT-C-10 | `test_setup` `set_daedalus_int` na symbolu z listy, potem `restore` | wartość wraca do pierwotnej, `testsetup.restored` w zdarzeniach | |
| RT-C-11 | `test_setup` `remove_item` po `give_item` | ilość wraca do stanu początkowego | |
| RT-C-12 | `player_walk_to` z `route` z `waynet_route` na krótkim odcinku | `route.status` `completed`, `teleported:false`, kolejne punkty osiągane | Czy postać faktycznie idzie po trasie, a nie tylko dociera do celu. |
| RT-C-13 | `player_walk_to` z `route` zablokowaną przeszkodą | `route_stuck` lub `route_off_route` z `route.terrain_probe` | Sonda terenu to heurystyka. |
| RT-C-14 | `player_move` `direction:"keys"` z `GAME_SNEAK`+`GAME_UP` i `expect_body_state:"sneak"` | `modifier_effect_observed:true` | |
| RT-C-15 | `player_move` z `expect_body_state` niezgodnym ze skutkiem | `expected_body_state_not_observed` | Brak fałszywego sukcesu. |
| RT-C-16 | `player_state` z księgą czarów (postać z runami) | `progression.magic.spells` zgodne z ekwipunkiem, `book_active` poprawne po dobyciu magii | |
| RT-C-17 | `player_state` po dobyciu łuku z amunicją | `ranged.munition_in_hand`, `weapon_mode` zgodne z grą | |
| RT-C-18 | `player_state.progression.guild` dla bohatera w różnych gildiach | `guild`/`true_guild`/`name` zgodne z `Hero_Guild` w skryptach | |
| RT-C-19 | `combat_engage` z `tactics:"adaptive"` na `YGOBBO_GREEN` | w `combat.telemetry` każda decyzja ma wynik; zdarzenia `combat.action_outcome` | Sprawdź, czy `inference` nie przypisuje bloku bez dowodu. |
| RT-C-20 | `combat_engage` adaptive z dwoma wrogami | `target_switches` > 0 lub brak przełączeń uzasadniony | |
| RT-C-21 | `visual_diagnostics` `inspect` na pochodni (zCVobLight) | `effect.kind:"light"`, `range` > 0, `turned_on` zgodne z obrazem | |
| RT-C-22 | `visual_diagnostics` `inspect` na `zCVobSound` | `effect.kind:"sound"`, nazwa dźwięku, promień | |
| RT-C-23 | `visual_diagnostics` `scan` z `budget_ms:5` w dużym świecie | `partial:true`, `next_cursor` ustawiony; wznowienie kończy skan | Sprawdź brak zacięć. |
| RT-C-24 | Sekwencja v2 `v2-repeat-diagnostics.json` (3 powtórzenia) | `aggregate.pass_rate` 1.0 | |
| RT-C-25 | Sekwencja v2 z checkpointem: przerwij i wznów (`-Resume`) | wznowienie od kroku po checkpoint, zgodny SHA-256 | |
| RT-C-26 | Sekwencja `v2-combat-fixture-cleanup.json` | po walce `cleanup_steps` przywracają ekwipunek/atrybuty | |
| RT-C-27 | Plik żądania ucięty w połowie | brak odpowiedzi, wpis `malformed_request` w `diagnostics.jsonl`, kolejne żądanie działa | |
| RT-C-28 | Żądanie z `expires_at_unix_ms` w przeszłości | błąd `timeout` | |
| RT-C-29 | Żądanie > 64 KiB | `request_too_large` w diagnostyce, plik usunięty | |
| RT-C-30 | Zmiana świata (wczytanie zapisu) w trakcie `monitor` | `world_changed`, brak awarii gry | |
| RT-C-31 | Zamknięcie gry w trakcie żądania, ponowne uruchomienie | brak starej odpowiedzi dla nowego `id` | |
| RT-C-32 | `Measure-DevBridgeLatency.ps1 -Count 50` | `failures:0`, p95 podany | Wartość informacyjna, bez progu. |
| RT-C-33 | Zgodność wsteczna: 79 komend z v0.4.0 z żądaniami z v0.4.0 | te same pola odpowiedzi | `Invoke-BackwardCompatibilityTests.ps1` plus ręczny przegląd. |
| RT-C-34 | `ping` → porównanie `capabilities` z `docs/api-commands.json` | zgodność dla wszystkich 82 komend | |
| RT-C-35 | `waynet_route` z `include_passages:true` na trasie przez znane drzwi | w `passages` drzwi z `kind:"door"`, `vob_id`, `step_index` zgodny z trasą | Skojarzenie geometryczne: sprawdź, czy nie ma fałszywych dopasowań. |
| RT-C-36 | `player_walk_to` z `route` i `replan` przy zablokowanym przejściu (np. zamknięta krata) | `route.replans` niepusty, nowa trasa omija krawędź, brak teleportu; przy `passage_policy:"report"` na drzwiach `route_blocked_by_passage` | |
| RT-C-37 | Po `route_blocked_by_passage`: `vob_interact` na drzwiach i ponowny marsz tą samą trasą | marsz kończy się `target_reached` | |
| RT-C-38 | `player_walk_to` z `follow` za idącym NPC, `duration_ms` 15000 | `follow_completed`, `follow.walk_ms` > 0, dystans końcowy ≤ `max_distance` | Czy zatrzymanie (`hold`) faktycznie zwalnia klawisz ruchu. |
| RT-C-39 | `follow` za NPC, który znika lub ginie | `follow_target_lost` | |
| RT-C-40 | `monitor` NPC (`reference_vob` = gracz) podczas eskorty z gry | `escort_analysis.verdict` zgodny z obserwacją | |

## Blokady (BLOCKED) i eksperymenty

Patrz [COMPLETION-STATUS.md](COMPLETION-STATUS.md), sekcja „Zablokowane”: dla każdej pozycji opisano przyczynę techniczną, rozważone opcje i dokładny eksperyment dla lokalnego agenta.
