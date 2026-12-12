🇵🇱 Polski | [🇬🇧 English](PERFORMANCE-ANALYSIS.en.md)

# Analiza wydajności i stabilności (etap E, kandydat chmurowy)

**Status:** analiza statyczna kodu + procedury pomiarowe. **Żaden pomiar FPS/CPU/RAM nie został wykonany** (brak Gothic II w chmurze). Dokument nie zawiera żadnych liczb wydajnościowych z gry; wszystkie liczby poniżej to limity zapisane w kodzie.

## 1. Gdzie wtyczka zużywa czas

| Źródło | Kiedy działa | Koszt (z kodu) | Ograniczenie |
|---|---|---|---|
| Pompa IPC (`pumpBridgeRuntime`) | co klatkę w hookach renderu/menu | sprawdzenie pliku żądania (jeden `exists`), brak pracy bez żądania | jedno żądanie na raz, limit życia żądania 180 s |
| Parsowanie JSON | na żądanie | rozmiar żądania ograniczony (klient odrzuca >65536 B) | błędne pliki nie są wykonywane |
| Dziennik zdarzeń | stale, gdy zdarzenia występują | bufor pierścieniowy `kMaximumRuntimeEventCapacity = 2048` | pamięć ograniczona, dysk nie rośnie bez granic |
| Hooki zdarzeń (OnTrigger, Mover, MobInter, OnDamage, Parade…) | stale po załadowaniu | wąska ścieżka: zapis do bufora zdarzeń | bez operacji na dysku w hooku |
| Hook `PlayerHuman::DoAI` | stale; praca tylko gdy aktywne `player_*` | poza sterowaniem natychmiastowy powrót | domyślnie `allow_player_control=false` |
| Hook `zCParser::DoStack` (`script_trace`) | **hook zawsze zainstalowany**; praca tylko gdy trace aktywny | gdy nieaktywny: odczyt flagi i powrót | włączenie wymaga `allow_script_tracing`; auto-stop (`max_duration_ms` 1000–600000, domyślnie 60000); bufory ograniczone (głębokość stosu, `recent_` deque o stałym limicie) |
| `monitor` (npc/vob/daedalus/performance) | do `duration_ms` (100–30000) | próbkowanie co `interval_ms` (50–5000), `max_samples` 1–256 | jeden monitor naraz |
| `scan_*` / `visual_diagnostics scan` | na żądanie | budżet czasu `budget_ms` 1–50 ms na klatkę, kursor wznawiający, `partial`/`budget_exhausted` | skan nie blokuje klatki powyżej budżetu |
| Rozwiązywanie vob po id (`resolveVobHandle`) | na żądanie | **naprawione w audycie:** wspólna migawka żywych vobów na klatkę (ten sam świat, ten sam czas, ≤50 ms) zamiast pełnego skanu świata na każde wywołanie | migawka unieważniana zmianą świata |
| Planowanie tras (`RoutePlanner`, `RouteSupervisor`) | na żądanie / przy replanowaniu | Dijkstra na grafie waynetu; skan przejść z flagą `passage_scan_truncated` | liczba replanów ograniczona (`-MaximumReplans`/`max_replans`) |
| Kontroler walki | tylko gdy aktywny | telemetria obserwowana co klatkę (proste liczniki) | `allow_combat_control=false` domyślnie; limity czasu |
| Telemetria wydajności (`monitor performance`) | na żądanie | czas klatki, pamięć procesu, CPU procesu (psapi) | próbki CPU = 0 ignorowane |

## 2. Poprawki statyczne wykonane w tym etapie

- Wspólna migawka żywych vobów (wcześniej pełne przejście przez świat przy każdym rozwiązywaniu uchwytu).
- Monitor wydajności nie zgłasza fałszywego skoku CPU przy próbce `processCpuTime100ns()==0`.
- Skan wizualny liczy faktycznie przeiterowane obiekty i sprawdza budżet także przy filtrze `class_contains`.
- `script_trace`: automatyczne zatrzymanie, licznik przepełnienia stosu zamiast nieograniczonego wzrostu.
- Pompa wykonawcza z ochroną per etap (wyjątek w jednym etapie nie zatrzymuje pozostałych).

## 3. Znane nierozstrzygnięte ryzyka (WYMAGAJĄ POMIARU W GRZE)

1. Narzut hooka `DoStack` w stanie nieaktywnym (hook nie może być tanio odinstalowany). Jeśli pomiar A/B (scenariusz 3 poniżej) pokaże odczuwalny koszt, należy ocenić odpinanie hooka.
2. Koszt `visual_diagnostics scan` i `scan_*` na dużych światach przy budżecie 50 ms.
3. Czas pętli planowania trasy na dużych waynetach.
4. Czy `frameTimeFloat` jest skalowany czynnikiem ruchu (wpływa na interpretację czasu klatki; rozważyć `ztimer->frameTime`).

## 4. Scenariusze porównawcze (do wykonania lokalnie)

| # | Scenariusz | Cel | Narzędzie |
|---|---|---|---|
| 1 | Gothic bez DevBridge (DLL usunięty z testbedu) | linia bazowa | `monitor performance` niedostępny; użyć zewnętrznego narzędzia (np. Menedżer zadań/PresentMon) przez ten sam czas i scenę |
| 2 | DevBridge załadowany, brak klientów | koszt samego ładowania/pompy | jak wyżej |
| 3 | Aktywne `script_trace` vs wyłączone | koszt hooka DoStack | RTL-17-03 + RTL-11-xx |
| 4 | Podstawowa diagnostyka (`ping`, `player_state`) co 250 ms | koszt IPC | `Measure-DevBridgeLatency.ps1` |
| 5 | Aktywny monitor (`monitor npc`, `interval_ms 50`) | koszt próbkowania | `monitor performance` równolegle nie jest możliwy (jeden monitor): mierzyć zewnętrznie |
| 6 | Intensywne skanowanie (`visual_diagnostics scan`, `budget_ms 50`) | koszt skanu | czas klatki z zewnętrznego narzędzia |
| 7 | Kontroler walki (`combat_start` adaptacyjny) | koszt kontrolera | RTL-06-xx + zewnętrzny pomiar |
| 8 | Nawigacja (`player_walk_to route`, follow) | koszt planowania/replanu | RTL-07-xx |

Zasady pomiaru: ta sama scena, ten sam zapis, ≥3 powtórzenia, ≥30 s na wariant, odrzucić pierwsze 5 s, raportować medianę i p95 oraz wersję/SHA DLL. Wynik zapisywać w katalogu przebiegu runnera (`build/validation-runs/<RunId>/`). Nie wolno przedstawiać wyników jako wydajności „w ogóle”: dotyczą jednej maszyny i sceny.

## 5. Narzędzia pomiarowe

- `monitor` z `target_type:"performance"` (`duration_ms`, `interval_ms`, `max_samples`): czas klatki, RAM, CPU procesu.
- `client/powershell/Measure-DevBridgeLatency.ps1 -Count N [-Command ping] [-SummaryPath ...]`: opóźnienie ścieżki klienta (zawiera start PowerShell; opisuje całą ścieżkę, nie samą wtyczkę).
- Scenariusze runnera: RTL-17-01..03, RTL-18-01.

## 6. Dysk i pamięć

Wtyczka zapisuje w katalogu wymiany tylko żądanie/odpowiedź/stan (nadpisywane), bez rosnących logów. Historia przebiegów walidacji tworzona jest po stronie klienta w `build/validation-runs` (rośnie z liczbą przebiegów; czyścić ręcznie, skrypty niczego nie usuwają automatycznie).
