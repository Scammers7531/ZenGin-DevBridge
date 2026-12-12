🇵🇱 Polski | [🇬🇧 English](LOCAL-VALIDATION-PLAN.en.md)

# Plan walidacji lokalnej (dla agenta lokalnego)

Kandydat chmurowy `1.0.0-rc.cloud.1` **nie jest** wydaniem stabilnym. Wszystko w grze ma status NOT RUN do czasu uruchomienia. Zielone CI oznacza tylko: kompiluje się (MSVC x86), testy przenośne i testy PowerShell przechodzą.

## 1. Środowisko (G1–G3)

- Repozytorium lokalne: sprawdź stan (`git status`, `git log -1`), nie resetuj niezapisanych zmian. Katalog roboczy jest konfigurowalny; skrypty używają ścieżek względnych do repozytorium.
- **Izolowany testbed**: osobna kopia Gothic II NK (np. `<repo>\build\testbed`), osobny slot zapisu. Projekt „GO3 DEV” oraz instalacje użytkowe są poza zakresem i nie wolno ich modyfikować.
- Punkt wycofania: oficjalne v0.4.0 (tag `v0.4.0`, SHA-256 DLL `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`).
- Żadnych plików gry w repozytorium; żadnego automatycznego usuwania danych użytkownika.

## 2. Pozyskanie kandydata

Wariant A (artefakt CI, retencja 30 dni dla pakietu `ZenGinDevBridge-dev-package-<sha>`, 14 dni dla samej DLL): pobierz z zakładki Actions, porównaj `Get-FileHash` z `MANIFEST.json`/`SHA256SUMS.txt`.
Wariant B (po wygaśnięciu artefaktu): zbuduj z przypiętego commita: `git clone --recurse-submodules`, `git checkout <SHA z MANIFEST.json>`, `git submodule update --init --recursive`, następnie `scripts/build.ps1` (parametry `-ToolchainRoot`, `-CMakePath`, `-NinjaPath` lub zmienne `DEVBRIDGE_*`) albo `cmake --preset g2a-release` + `cmake --build --preset g2a-release` (wynik w `build/g2a-release`). Zbuduj pakiet: `scripts/New-DevPackage.ps1 -DllPath <dll> -SourceArchive`, sprawdź: `scripts/Test-DevPackage.ps1 -PackagePath <zip> -CheckDllBytes`. Skrypt `scripts/package.ps1` służy wyłącznie do pakietu wydania v0.4.0 i nie jest używany dla kandydata. Zbudowana lokalnie DLL ma inny SHA-256 niż artefakt CI; zapisz oba.

## 3. Wdrożenie tylko do testbedu

```
scripts/Update-DevTestbed.ps1 -TestbedRoot <testbed> -PackagePath <zip> -ExpectedDllSha256 <hash> -ConfigSample validation-testbed [-InitializeMarker]
```
Skrypt wymaga znacznika `.devbridge-testbed` (tworzonego jawnie przez `-InitializeMarker`), odmawia ścieżek zawierających `GO3`, odmawia przy działającym procesie gry z testbedu, weryfikuje paczkę, PE x86 i SHA-256, robi kopię zapasową DLL i configu do `_devbridge_backups/<znacznik czasu>/` (z hashami) i kopiuje wyłącznie do `System\Autorun`. Wycofanie: `scripts/Restore-DevTestbed.ps1 -TestbedRoot <testbed> [-BackupId <id>]` lub `-OfficialDll <v0.4.0 dll>` (po sprawdzeniu SHA oficjalnej DLL). Żaden skrypt nie usuwa zapisów gry ani nie zabija procesów. Próba na „suchym” przebiegu: `-WhatIf`.

Config: `config-samples/ZenGinDevBridge.config.safe.json` (wszystko wyłączone) i `...validation-testbed.json` (uprawnienia włączone, `allow_scenario_start` wyłączone, `test_setup_symbols` pusty; dopisz symbole zgodnie ze scenariuszem).

## 4. Runner wzorcowy

`client/powershell/Invoke-DevBridgeLocalValidation.ps1` wybiera scenariusze z `tests/runtime/catalog.json` (59 scenariuszy, 20 grup, ID `RTL-GG-NN`), wykonuje je istniejącym `Invoke-DevBridgeTestSequence.ps1` i zapisuje dowody w `build/validation-runs/<RunId>/` (`environment.json` z SHA DLL i commitem, `run-state.json`, `summary.md`, `history.jsonl`, na scenariusz: `report.json`, `summary.md`, `meta.json`).

```
# podgląd bez uruchamiania
pwsh client/powershell/Invoke-DevBridgeLocalValidation.ps1 -GameRoot <testbed> -List
pwsh ... -Profile smoke -GameRoot <testbed> -DllPath <dll> -ExpectedDllSha256 <hash>
pwsh ... -Profile readonly -GameRoot <testbed>
pwsh ... -Profile standard -GameRoot <testbed> -AllowMutations -ScenarioParametersJson '{...}'
pwsh ... -Resume -RunId <id>      # kontynuacja, związana z wersją wtyczki i SHA DLL
pwsh ... -RetryFailed -RunId <id> # powtórz tylko FAIL/AMBIGUOUS
```
Zasady: scenariusze zmieniające stan nie uruchomią się bez `-AllowMutations`; manualne i eksperymentalne wymagają `-IncludeManual`/`-IncludeExperimental`; runner nigdy nie zmienia configu gry; wymagane parametry (`@CONFIGURE`: NPC, przedmiot, waypointy) dostarczasz w `-ScenarioParametersJson` po sprawdzeniu, że istnieją w świecie (inaczej BLOCKED); po każdym scenariuszu zmieniającym stan runner pinguje wtyczkę (brak odpowiedzi → AMBIGUOUS, reszta BLOCKED).

Statusy: PASS, FAIL, BLOCKED (brak warunku/uprawnienia/parametru), SKIPPED (celowo pominięty), PARTIAL (część automatyczna OK, sprawdzenia ręczne nadal wymagane), AMBIGUOUS (stan nieznany), NOT RUN.

## 5. Fazy

| Faza | Zakres | Grupy | Profil / zgoda |
|---|---|---|---|
| 1 | Start: instalacja, ping, config, zdolności | 1, 2 | smoke |
| 2 | Regresja v0.4.0 (79 odziedziczonych poleceń) | 3, 4 | compat, readonly |
| 3 | Nowe odczyty (stan gracza, NPC, nawigacja planowanie, diagnostyka wizualna, monitoring) | 4, 10, 15, 17 | readonly |
| 4 | Nowe kontrolery: ruch, nawigacja, podążanie, walka, dialogi, ekwipunek, obiekty, wyzwalacze, test_setup | 5–9, 12–14, 16 | standard + `-AllowMutations` |
| 5 | Eksperymentalne: skoki/skradanie, adaptacyjna taktyka, script_trace, diagnostyka wizualna scan | oznaczone `experimental` | `-IncludeExperimental` |
| 6 | Nierozwiązane mechaniki: magia, łuk/kusza, tworzenie obiektów, VDFS | `docs/research/D1…D5` | ręcznie, wg dokumentów badawczych |
| 7 | Stabilność długa, wydajność (`docs/PERFORMANCE-ANALYSIS.md`), anulowanie/awarie, zmiana świata, zapis/wczytanie, sprzątanie | 17–20 | full |

Każdą fazę zaczynaj od `ping` i sprawdzenia `capabilities`. Po fazach 4–7 wykonaj `test_setup restore`, `combat_cancel`, `script_trace stop` i sprawdź, że wtyczka odpowiada.

## 6. Standard dowodów

Dla każdego scenariusza: ID, status, SHA-256 DLL, wersja wtyczki, commit, wersje Gothic/Union, surowy raport JSON, a dla sprawdzeń ręcznych: obserwacja (zrzut ekranu lub opis) i kto/kiedy. Niepowodzenie: oczekiwane vs rzeczywiste, kroki odtworzenia, dołączone `diagnostics.jsonl`. Nie podawaj liczb wydajności bez narzędzia pomiarowego i opisu sceny.

## 7. Kryteria

- **Następny kandydat testowy:** wszystkie fazy 1–3 PASS, brak FAIL klasy P0/P1 w fazie 4, każdy FAIL opisany.
- **Wydanie publiczne (preview):** fazy 1–5 bez otwartych P0/P1, regresja v0.4.0 PASS, wydajność zmierzona (scenariusze 1–4), dokumentacja zaktualizowana o wyniki.
- **Stabilne v1.0.0:** dodatkowo faza 7 PASS, rozstrzygnięte lub jawnie wyłączone funkcje z fazy 6, zgoda właściciela. Nie publikuj go bez osobnej zgody.
