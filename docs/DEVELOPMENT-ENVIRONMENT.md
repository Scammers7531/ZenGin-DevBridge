🇵🇱 Polski | [🇬🇧 English](DEVELOPMENT-ENVIRONMENT.en.md)

# Lokalne środowisko rozwoju

## Zasada pracy

Używaj jednej aktywnej kopii repozytorium i wykonuj kompilację oraz testy względem jej własnego katalogu `build`. Dla obecnego stanowiska aktywnym checkoutem jest `<project-root>`. Nie rozwijaj projektu w dodatkowej kopii na pulpicie. Ścieżki toolchainu specyficzne dla komputera zapisuj wyłącznie w ignorowanym przez Git pliku `build/toolchain/local-toolchain.json`.

## Kompilacja i testy runtime

Skrypt kompilacji sam odczytuje lokalny toolchain, CMake i Ninja. Przed kompilacją i testami sprawdza wolne miejsce. Runtime testy zapisujące lub zmieniające stan bohatera tworzą przed rozpoczęciem zweryfikowany checkpoint katalogu zapisów. Pierwszy checkpoint jest bazowy; identyczne zestawy są pomijane, a różniące się są zachowywane jako unikalne. Unikalne checkpointy nie są automatycznie usuwane.

```powershell
pwsh -NoProfile -File .\scripts\build.ps1
pwsh -NoProfile -File .\tests\Invoke-RuntimeSmokeTests.ps1 -GameRoot .\build\testbed -ExpectedPluginVersion 0.4.5
pwsh -NoProfile -File .\tests\Invoke-PlayerControlTests.ps1 -GameRoot .\build\testbed -ExpectedPluginVersion 0.4.5
```

Checkpointy trafiają do `build/testbed/_devbridge_backups/rotation`. Próg wolnego miejsca wynosi domyślnie 2 GiB i można go zmienić przez `DEVBRIDGE_MIN_FREE_GIB`. Zapis prywatnej ścieżki toolchainu, buildy, testbed i wyniki lokalne nie trafiają do commita.

## Przenoszenie projektu

Nie przenoś samego katalogu roboczego Git, jeśli ma powiązane worktree. Najpierw zapisz zmiany robocze i nowe pliki, sprawdź `git worktree list` oraz submoduły, a następnie przenieś lub odtwórz worktree przez Git. Konfiguracja CMake zawiera ścieżki bezwzględne; po zmianie lokalizacji skonfiguruj osobny katalog build, nie używaj starego cache jako dowodu poprawnej migracji.

```powershell
git status --short --branch
git worktree list
git submodule status --recursive
pwsh -NoProfile -File .\scripts\build.ps1 -BuildDirectoryOverride build\g2a-release-relocated
pwsh -NoProfile -File .\client\powershell\Query-DevBridge.ps1 -GameRoot .\build\testbed -Command ping
```

`build.ps1` zapisuje obok DLL metrykę `ZenGinDevBridge.build.json` z rewizją i identyfikatorami źródeł. `tools/Package-Navigation.ps1` pakuje tylko DLL z pasującą metryką z zatwierdzonych źródeł.

Kopię źródłową, toolchain i testbed zachowaj do czasu sprawdzenia lokalnego commita, sum DLL, poprawnej odpowiedzi `ping` i stanu procesów. Przenoś wyłącznie do folderu kwarantanny pliki, których odpowiedniki zostały zweryfikowane. Nie przenoś zasobów używanych przez inne narzędzia.
