[🇵🇱 Polski](RELEASE-CANDIDATE-VERIFICATION.md) | [🇬🇧 English](RELEASE-CANDIDATE-VERIFICATION.en.md)

# Weryfikacja kandydata deweloperskiego (`1.0.0-rc.cloud.1`)

To NIE jest wydanie stabilne ani publikowane. Dokument opisuje, co zostało zweryfikowane automatycznie w chmurze, a czego nie.

## Artefakty

| Pole | Wartość |
|------|---------|
| Gałąź | `development/v1.0.0-completion-cloud` |
| Ostatni commit z kodem | `a69c15a67a26386165d63b5af2c06ea7d6c72482` |
| Przebieg Actions | run `48978076576` (workflow `dev-build`), 4 zadania `success` |
| Artefakt DLL | `ZenGinDevBridge-dev-a69c15a67a26386165d63b5af2c06ea7d6c72482` (id `16618089267`, 789 668 B, retencja 14 dni, wygasa 2026-12-26) |
| Artefakt pakietu | `ZenGinDevBridge-dev-package-a69c15a67a26386165d63b5af2c06ea7d6c72482` (id `16618680626`, 2 147 010 B, retencja 30 dni, wygasa 2027-01-11) |
| SHA-256 `ZenGinDevBridge.dll` (x86, Release) | `E03C05F7E038D3D3BD57CE11DA846D0B5A7D8EA5DE8A57D3BADA56BA604AB7F8` (z logu `windows-x86-dll`) |
| SHA-256 pakietu `.zip` | `AFD41610121E7960E865F5B8F968617F69E1D80BBCFC80C0AD0DA01EE156772A` (z logu `dev-package`) |

Artefakty nie są w repozytorium; pobiera się je z zakładki Actions. Środowisko chmurowe nie ma dostępu do hosta magazynu artefaktów, więc pliki nie zostały pobrane ani zważone ponownie; skróty pochodzą z logów workflow. Po wygaśnięciu artefaktu zbuduj z przypiętego commita ([LOCAL-VALIDATION-PLAN.md](LOCAL-VALIDATION-PLAN.md), sekcja 2). Późniejsze commity (dokumentacja) uruchamiają własne buildy z własnym `BUILD-INFO.txt`.

## Wyniki automatyczne (CI PASS dla commita `a69c15a`)

| Zadanie | Zakres | Wynik |
|---------|--------|-------|
| `portable-tests` | testy przenośne g++ (394 sprawdzenia w 13 zestawach + 65 651 iteracji testów własności/mutacji), te same pod ASan+UBSan, ścisłe ostrzeżenia i clang-tidy, `check_command_catalog.py` (82 komendy), `check_runtime_catalog.py` (59 scenariuszy, 20 grup) | success |
| `powershell-tests` | mock protokołu, trasy, blokady klienta, porównania, sekwencje v2, watcher, parsowanie skryptów, runner lokalny z atrapą klienta, skrypty wdrożenia/wycofania testbedu | success |
| `windows-x86-dll` | kompilacja MSVC x86 Release | success |
| `dev-package` | budowa pakietu, `Test-DevPackage.ps1 -CheckDllBytes` (zawartość, manifest, sumy, PE x86, wersja w DLL), katalog z rozpakowanego pakietu, wdrożenie prawdziwego pakietu do tymczasowego testbedu i wycofanie | success |

## Czego NIE zweryfikowano

- Żadne zachowanie w Gothicu II NK (kompilacja i testy jednostkowe nie dowodzą działania w silniku). Procedura: [LOCAL-VALIDATION-PLAN.md](LOCAL-VALIDATION-PLAN.md), katalog `tests/runtime/catalog.json`, macierze [RUNTIME-MATRIX-COMPLETION.md](RUNTIME-MATRIX-COMPLETION.md) i [V1.0.0-CLOUD-READINESS.md](V1.0.0-CLOUD-READINESS.md).
- Pozycje zablokowane (magia, łuk, tworzenie obiektów, VDFS): [COMPLETION-STATUS.md](COMPLETION-STATUS.md), [docs/research](research/D1-MAGIC.md).
- Założenie dla `script_trace`: `DoStack` otrzymuje pozycję stosu symbolu zgodną z `GetStackPos` (RT-C-06, RTL-11-02).
- Wydajność: żadnych pomiarów ([PERFORMANCE-ANALYSIS.md](PERFORMANCE-ANALYSIS.md)).
- Powtarzalność binarna DLL i pobranie artefaktów z lokalnej maszyny.

Wersję stabilną v1.0.0 ogłasza dopiero właściciel po raporcie z prawdziwych testów. Nie utworzono tagów ani wydań, `main` nie został zmieniony.
