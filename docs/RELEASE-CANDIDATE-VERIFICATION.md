[🇵🇱 Polski](RELEASE-CANDIDATE-VERIFICATION.md) | [🇬🇧 English](RELEASE-CANDIDATE-VERIFICATION.en.md)

# Weryfikacja kandydata deweloperskiego (v1.0.0-completion)

To NIE jest wydanie stabilne ani publikowane. Dokument opisuje, co zostało zweryfikowane automatycznie w chmurze, a czego nie.

## Artefakt

| Pole | Wartość |
|------|---------|
| Gałąź | `development/v1.0.0-completion-cloud` |
| Commit źródłowy buildu | `789476bb27ad83accfb9668dd64972983206a7a6` |
| Przebieg Actions | run `48967098910` (workflow `dev-build`), wszystkie 3 zadania `success` |
| Artefakt | `ZenGinDevBridge-dev-789476bb27ad83accfb9668dd64972983206a7a6` (id `16613423779`, 758 694 B, retencja 14 dni) |
| SHA-256 `ZenGinDevBridge.dll` (x86, Release) | `94812E2C8E25491494A326B1F875386ACAE07F3099C020CB4285971332B62BAA` (z logu zadania `windows-x86-dll`) |

Uwagi: artefakt nie jest w repozytorium; pobiera się go z zakładki Actions. Środowisko chmurowe nie ma dostępu do hosta magazynu artefaktów, więc DLL nie został tu pobrany ani zważony ponownie; SHA-256 pochodzi z logu workflow. Późniejsze commity (np. ten dokument) uruchamiają nowe buildy z własnym `BUILD-INFO.txt`; przy weryfikacji lokalnej porównuj hash z plikiem `BUILD-INFO.txt` pobranego artefaktu.

## Wyniki automatyczne (CI PASS dla commita `789476b`)

| Zadanie | Zakres | Wynik |
|---------|--------|-------|
| `portable-tests` | testy przenośne g++ (CombatControllerCore 32, CombatTactics 61, CombatTelemetry 25, BodyState 15, NpcBehavior 25, RoutePlanner 46, SampleStats 14, VisualFindings 33, RequestEnvelope 56, ConfigCheck 13, ScriptTrace 23) oraz `check_command_catalog.py` (82 komendy, katalog parametrów aktualny, schematy kopert poprawne) | success |
| `powershell-tests` | mock protokołu, walidacja runnera sekwencji i tras, blokady klienta, porównania, sekwencje v2, watcher, parsowanie wszystkich skryptów | success |
| `windows-x86-dll` | kompilacja MSVC x86 Release | success |

Testy przenośne uruchomiono także lokalnie z `clang++`.

## Czego NIE zweryfikowano

- Żadne zachowanie w Gothicu II NK (kompilacja i testy jednostkowe nie dowodzą działania w silniku). Procedura: [LOCAL-AGENT-GUIDE.md](LOCAL-AGENT-GUIDE.md), macierz: [RUNTIME-MATRIX-COMPLETION.md](RUNTIME-MATRIX-COMPLETION.md) (34 nowe scenariusze) oraz 27 z [V1.0.0-CLOUD-READINESS.md](V1.0.0-CLOUD-READINESS.md).
- Pozycje zablokowane (magia, łuk, tworzenie obiektów, VDFS i inne): [COMPLETION-STATUS.md](COMPLETION-STATUS.md).
- Założenie dla `script_trace`: argument `DoStack` jest offsetem symbolu (RT-C-06).

Wersję stabilną v1.0.0 ogłasza dopiero właściciel po raporcie z prawdziwych testów. Nie utworzono tagów ani wydań, `main` nie został zmieniony.
