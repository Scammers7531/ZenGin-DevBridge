🇵🇱 Polski | [🇬🇧 English](CLOUD-FINAL-HANDOVER.en.md)

# Przekazanie prac chmurowych (CLOUD-FINAL-HANDOVER)

Ostatni etap chmurowy. **Kandydat nie jest wydaniem stabilnym.** Nie utworzono tagu, wydania ani zmiany w `main`; nie było force push ani przepisywania historii. Zachowanie w Gothicu II NotR **nie zostało zweryfikowane** (brak gry w chmurze): zielone CI oznacza tylko kompilację MSVC x86, testy przenośne i testy PowerShell.

## 1. Stan projektu

| Pole | Wartość |
|---|---|
| Gałąź | `development/v1.0.0-completion-cloud` (zawiera wcześniejsze gałęzie `development/v0.4.5-cloud` … `v1.0.0-cloud`, wszystkie zachowane) |
| Ostatni commit z kodem/CI | `a69c15a67a26386165d63b5af2c06ea7d6c72482`; późniejsze commity to wyłącznie dokumentacja i uruchamiają własne przebiegi CI |
| Wersja kandydata | `1.0.0-rc.cloud.1` (`ping.plugin_version`; zmienna CMake `DEVBRIDGE_VERSION_STRING`) |
| Komendy API | 82 (79 odziedziczonych z v0.4.0, bez zmian nazw; +3: `test_setup`, `visual_diagnostics`, `script_trace`); 46 tylko do odczytu, 36 zmieniających stan; protokół 1 |
| Workflow CI | `dev-build`, przebieg `48978076576`: `portable-tests`, `powershell-tests`, `windows-x86-dll`, `dev-package` — wszystkie `success` |
| Artefakty | `ZenGinDevBridge-dev-package-<sha>` (pakiet, retencja 30 dni, wygasa 2027-01-11) i `ZenGinDevBridge-dev-<sha>` (sama DLL, 14 dni, wygasa 2026-12-26); host artefaktów jest niedostępny z chmury, więc pliku nie pobrano i nie zważono ponownie |
| SHA-256 `ZenGinDevBridge.dll` (z logu `windows-x86-dll`) | `E03C05F7E038D3D3BD57CE11DA846D0B5A7D8EA5DE8A57D3BADA56BA604AB7F8` |
| SHA-256 pakietu `.zip` (z logu `dev-package`) | `AFD41610121E7960E865F5B8F968617F69E1D80BBCFC80C0AD0DA01EE156772A` |
| Punkt wycofania | oficjalne v0.4.0, SHA-256 DLL `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770` |

Kolejne przebiegi CI (po commitach dokumentacji) budują te same źródła, ale nie ma gwarancji identycznego skrótu DLL (powtarzalność binarna nie jest sprawdzona); zawsze porównuj z `BUILD-INFO.txt`/`MANIFEST.json` artefaktu, który instalujesz.

## 2. Co zrobiono

- **Audyt niezależny (A1–A5):** pamięć/wskaźniki, współpraca kontrolerów, integracja Gothic API/Union (`script_trace`/`DoStack`), IPC i bezpieczeństwo API, zgodność z v0.4.0. Wyniki: 0 błędów P0, brak potwierdzonej regresji 79 odziedziczonych komend. Naprawiono 21 zgłoszeń (wg mojej klasyfikacji: 0 P0, 6 P1, 10 P2, 5 P3), m.in.: celowanie trasy w hooku `DoAI`, zmiana świata podczas trasy, pompa wykonawcza chroniona per etap, ponowne usuwanie żądania bez ponownego wykonania, mapowanie funkcji w `script_trace` (`GetStackPos`), przywracanie `test_setup` po zmianie świata, wspólna migawka żywych vobów, walidacja parametrów i automatyczne zatrzymanie `script_trace`, kasowanie zakłóceń CPU w monitorze wydajności, przejścia jednokierunkowe w skanie, bezpieczne UTF-8 w komunikatach błędów, walidacja `exchange_directory` i rozmiaru żądania po stronie klienta. Pełna lista w `CHANGELOG.md` i w historii commitów.
- **Nowe testy:** przenośne warstwy (394 deterministyczne sprawdzenia w 13 zestawach + 65 651 iteracji testów własności/mutacji), przebiegi ASan+UBSan, ścisłe ostrzeżenia + clang-tidy, katalogi (`check_command_catalog.py`, `check_runtime_catalog.py`), 2 nowe skrypty testów PowerShell (runner lokalny z atrapą klienta; wdrożenie/wycofanie testbedu), kontrola wdrożenia prawdziwego pakietu w CI. Liczby iteracji fuzz nie są liczbą niezależnych testów.
- **Scenariusze runtime dla lokalnego agenta:** `tests/runtime/catalog.json`: 59 scenariuszy w 20 grupach (41 sekwencji, 3 skrypty, 15 ręcznych; 30 tylko do odczytu, 29 zmieniających stan; 8 eksperymentalnych; 3 jawnie zablokowane) plus runner wzorcowy `Invoke-DevBridgeLocalValidation.ps1`. Wszystkie NOT RUN w grze.
- **Badania blokerów:** `docs/research/D1…D5` (magia, łuk/kusza, tworzenie obiektów, VDFS, zamki/drabiny/pływanie/rzemiosło): fakty z nagłówków, hipotezy, ryzyka, dokładny eksperyment lokalny, oczekiwane dane. Nic z tego nie zostało zaimplementowane na zgadywaniu.
- **Wydajność:** [PERFORMANCE-ANALYSIS.md](PERFORMANCE-ANALYSIS.md): koszty, poprawki statyczne, procedury pomiarowe; brak jakichkolwiek zmierzonych liczb.
- **Ergonomia agenta:** [AGENT-QUICKSTART.md](AGENT-QUICKSTART.md), katalog 82 komend, katalog parametrów, schematy kopert.
- **Środowisko lokalne i pakiet:** `scripts/New-DevPackage.ps1`, `Test-DevPackage.ps1`, `Update-DevTestbed.ps1`, `Restore-DevTestbed.ps1`, próbki konfiguracji, job `dev-package` (manifest z pełnym SHA, gałęzią, przebiegiem, kompilatorem, zależnościami, listą plików z sumami; weryfikacja zawartości i sum; archiwum źródeł).

## 3. Co zostało

- **Wymaga silnika (BLOCKED):** magia (`ReadySpell`), łuk/kusza, tworzenie obiektów scenariusza, mapowanie nazw VDFS: [docs/research](research/D1-MAGIC.md) i `blocked_reason` w katalogu.
- **Kod wymagający walidacji w grze (wszystko, co nowe):** `player_*` rozszerzenia, kontroler walki z taktyką, trasy/podążanie, `test_setup`, `script_trace`, `visual_diagnostics`, monitory. Szczególnie: czy `GetStackPos` zwraca poprawne pozycje funkcji (jeśli `top[0].function` jest zawsze `null` → błąd P1), mapowanie klawiszy ataku bocznego, zwalnianie przedmiotu po `RemoveFromInv`, skalowanie `frameTimeFloat`.
- **Częściowe/udokumentowane ograniczenia:** hook `DoStack` zawsze zainstalowany (nieaktywny = tania ścieżka, narzut niezmierzony); brak odzyskiwania starego `client.lock`; uszkodzone pliki żądań nie dostają odpowiedzi (diagnostyka w `diagnostics.jsonl`); `combat_status.tactics` bywa tekstem lub obiektem; zmiany zachowania runnera sekwencji względem v0.4.0 (timeout operacji zmieniającej stan → `AMBIGUOUS`).
- **Świadomie odłożone:** cokolwiek wymagające zgadywania zachowania silnika; nowe komendy; kolejna mapa drogowa.

## 4. Kolejność prac lokalnych

1. Przeczytaj [LOCAL-VALIDATION-PLAN.md](LOCAL-VALIDATION-PLAN.md) i [AGENT-QUICKSTART.md](AGENT-QUICKSTART.md).
2. Pobierz pakiet `ZenGinDevBridge-dev-package-<sha>` (albo zbuduj z przypiętego commita, jeśli wygasł), sprawdź SHA-256 z `MANIFEST.json`.
3. Przygotuj izolowany testbed (nie GO3/GO3 DEV), `Update-DevTestbed.ps1 -InitializeMarker` z próbką konfiguracji; zapewnij punkt wycofania v0.4.0.
4. Faza 1–2 (`-Profile smoke`, `compat`, `readonly`), faza 3, potem 4 z `-AllowMutations` i parametrami scenariuszy, faza 5, ręcznie faza 6 wg `docs/research`, faza 7 z pomiarami wydajności.
5. Wyniki zapisuj w `build/validation-runs/` i w `docs/COMPLETION-STATUS.md` (RUNTIME PASS/FAIL).

## 5. Kryteria

- **Następny kandydat testowy:** fazy 1–3 PASS, brak FAIL P0/P1 w fazie 4, każdy FAIL opisany i poprawiony lub zaakceptowany.
- **Wydanie publiczne (preview):** fazy 1–5 bez otwartych P0/P1, regresja v0.4.0 PASS, wydajność zmierzona, dokumentacja z wynikami, jawna zgoda właściciela.
- **Stabilne v1.0.0:** dodatkowo faza 7 PASS, funkcje fazy 6 rozstrzygnięte albo jawnie wyłączone, osobna zgoda właściciela. Nie publikowano.
