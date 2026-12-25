[🇵🇱 Polski](ADVANCED-TESTING.md) | [🇬🇧 English](ADVANCED-TESTING.en.md)

# Porównywanie, checkpointy i replay

Narzędzia klienta PowerShell 7 działają lokalnie. Raporty mogą zawierać dane świata i odpowiedzi API. Przechowuj je poza publicznym repozytorium i paczkami. Scenariusze wykonuj w izolowanym testbedzie z osobnymi zapisami.

Przykład `config/ZenGinDevBridge.config.example.json` zawiera wyłączone uprawnienia mutujące. W razie potrzeby skopiuj go do katalogu głównego izolowanej gry jako `ZenGinDevBridge.config.json` i włącz wyłącznie wymagane uprawnienia przed uruchomieniem gry.

## Porównanie

```powershell
& .\client\powershell\Compare-DevBridgeSequenceResults.ps1 -BeforePath .\build\before\suite.json -AfterPath .\build\after\suite.json -ReportPath .\build\comparison.json -SummaryPath .\build\comparison.md -DurationToleranceMs 100
```

Wejściem jest raport sekwencji lub zestawu. W zestawie porównywane są identyfikatory testów i numery prób, a następnie kroki. Raport rozdziela regresje funkcjonalne, błędy infrastruktury, naprawy, zmiany asercji, czasu i struktury. Zmiany parametrów, odcisków bazowych i środowiska powodują ostrzeżenia. Różne wersje DLL są oczekiwane przy porównaniu wydań, lecz wymagają oceny porównywalności. Starsze raporty mogą nie zawierać dowodów stanu bazowego. Kod zakończenia 1 oznacza wykrytą regresję, 2 niepełne porównanie, a 0 brak wykrytej regresji przy dostępnych zgodnych danych. Nowe testy i kroki są wymieniane osobno.

Porównanie uwzględnia kolejność kroków, osobne powtórzenia i porządkowanie. Błąd przywrócenia zapisu ma pierwszeństwo przed wynikiem podraportu. Sama zmiana identyfikatora wersji lub DLL jest informacyjna, jeśli pozostały kontekst jest zgodny. Niekompletne i niejednoznaczne wyniki nie potwierdzają braku regresji. Pliki z powtórzonymi nazwami pól są odrzucane.

Powtórzenia zachowują indywidualne odpowiedzi. Agregacja podaje statusy, udział PASS, powody błędów, kroki, medianę i percentyle metodą najbliższej rangi. P90 wymaga 10 próbek, P95 20, P99 100. Zmienność wyników nie dowodzi przyczyny. Nieudane próby pozostają w raporcie.

## Checkpoint

```powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\advanced-observe.json -GameRoot $gameRoot -CheckpointPath .\build\checkpoint.json -StopAfterStep world
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\advanced-observe.json -GameRoot $gameRoot -CheckpointPath .\build\checkpoint.json -Resume
```

Kontrolowane zatrzymanie zwraca CANCELLED. Checkpoint v2 zapisuje parametry, skrót scenariusza, slot, obserwowany świat, generację, progresję, ekwipunek, ukończone kroki i stan operacji w toku. Wznowienie sprawdza sumę i aktualny stan, ponownie odczytuje zakończone kroki oraz sprawdza ich asercje. Kroki z wait_for mogą spowodować bezpieczną odmowę. Checkpoint nie jest podpisany i nie stanowi kopii zapisu. Wznowienie jest ograniczone do ukończonych odczytów. Po rozpoczęciu mutacji lub utracie odpowiedzi przywróć bazę i uruchom scenariusz od początku. Checkpointy v1 wymagają nowego przebiegu. Mutujące kroki cleanup i powtórzenia nie są obsługiwane z checkpointem.

## Replay

```powershell
& .\client\powershell\Export-DevBridgeReplay.ps1 -SuiteReportPath .\build\after\suite.json -SequencePath .\tests\sequences\automated-player-setup.json -TestId setup -OutputDirectory .\build\replay
& .\client\powershell\Invoke-DevBridgeReplay.ps1 -ReplayDirectory .\build\replay -GameRoot $gameRoot -AllowMutations -ConfirmBaselineRestore
```

Eksport wymaga zgodnego źródła i potwierdzonego slotu. Replay wczytuje slot przez zestaw, sprawdza odcisk świata, progresji i ekwipunku, a następnie wykonuje scenariusz i porównuje raporty. Odcisk nie obejmuje wszystkich zmiennych fabularnych ani całego świata. Dla istotnych warunków dodaj kontrole bazowe w oryginalnym zestawie i zweryfikuj zapis przed replay. Raport można analizować bez gry przez porównywarkę. Replay nie odtwarza każdej klatki ani decyzji AI. Nie ponawia niejednoznacznych mutacji. Wymaga uprawnień klienta i pluginu oraz osobnego zapisu testowego.

Eksport wymaga zgodnych odcisków, slotu i świata przed próbą i po niej. Utrata odpowiedzi lub niepotwierdzony skutek przyjętej mutacji zatrzymuje dalsze działania. Przed kolejną próbą przywróć i sprawdź zapis. Pola koperty protokołu, w tym identyfikator i termin żądania, są zarządzane przez klienta i nie mogą być nadpisywane przez payload.

Po awarii klienta nowy klient może odzyskać rozpoznaną blokadę zakończonego procesu. Oczekujące żądanie pozostaje nienaruszone. Gdy odpowiedzi brak, odzyskanie następuje dopiero dziesięć sekund po terminie żądania. Wynik jest zapisywany jako niepotwierdzony w lokalnym pliku `abandoned.<id>.json`, a klient wstrzymuje kolejne mutacje do czasu [wyjaśnienia](API.md#niepotwierdzone-żądania). Starsze blokady bez informacji o właścicielu wymagają ręcznej kontroli.
