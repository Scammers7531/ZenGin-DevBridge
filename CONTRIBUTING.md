# Współtworzenie

[English version](CONTRIBUTING.en.md)

DevBridge — zapraszamy do współtworzenia dokumentacji, testów i implementacji. Przeczytaj [README.md](README.md), [instrukcje dla agentów](AGENTS.md) i [API](docs/API.md). Błąd zgłoś przez [Issues](https://github.com/Scammers7531/ZenGin-DevBridge/issues) z wersją/commitem, środowiskiem, minimalnymi krokami, wynikiem oczekiwanym i faktycznym oraz oczyszczonymi logami. Luki zgłaszaj zgodnie z [SECURITY.md](SECURITY.md).

Pracuj na własnym forku/gałęzi; proponuj małe, spójne zmiany przez pull request. Zachowaj PL/EN (polski obowiązujący), zgodność API i izolowane kopie testowe. Nie dołączaj plików gry, prywatnych modów, zapisów, sekretów, logów z danymi osobowymi ani wygenerowanych binariów. Raportuj faktycznie przeprowadzone testy; rozróżniaj testy syntetyczne i w grze. Zachowuj przypięte rewizje zależności i ich noty licencyjne. Publikacja upstream, wydania i scalenia wymagają zgody opiekuna; niezależne forki i użycie komercyjne lub zmiana przeznaczenia są dozwolone przez [MIT](LICENSE).

## Paczki

Do sprawdzenia pakowania użyj [Package-Navigation.ps1](tools/Package-Navigation.ps1) z bieżącą rewizją, bazowym ZIP-em i istniejącą DLL oraz jej rekordem kompilacji. Parametry wymagają jawnych wersji i sum. Stare skrypty są dostępne w [archiwum pakowania](tools/archive/packaging/README.md).

W przyszłych ZIP-ach sprawdzaj każdy względny link Markdown względem zawartości archiwum. Dołącz wskazany plik albo zamień link w kopii pakowanej na adres GitHub przypięty do odpowiedniej rewizji źródłowej; następnie zweryfikuj manifest i sumy ZIP. Nie zmieniaj opublikowanych archiwów.
