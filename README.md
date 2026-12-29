[🇵🇱 Polski](README.md) | [🇬🇧 English](README.en.md)

# ZenGin DevBridge — sterowanie Gothic II przez AI i automatyczne testowanie modów

[![Wydanie](https://img.shields.io/github/v/release/Scammers7531/ZenGin-DevBridge?label=wydanie)](https://github.com/Scammers7531/ZenGin-DevBridge/releases/latest) [![CI](https://github.com/Scammers7531/ZenGin-DevBridge/actions/workflows/dev-build.yml/badge.svg?branch=main)](https://github.com/Scammers7531/ZenGin-DevBridge/actions/workflows/dev-build.yml) [![Licencja MIT](https://img.shields.io/badge/licencja-MIT-blue)](LICENSE) ![Platforma](https://img.shields.io/badge/Windows-x86-lightgrey)

ZenGin DevBridge to otwartoźródłowa wtyczka Union dla **Gothic II: Noc Kruka** (Gothic 2). Udostępnia stan gry i polecenia sterujące przez lokalne API JSON. Skrypty, narzędzia modderskie i agenci AI mogą obserwować rozgrywkę, sterować bohaterem i sprawdzać działanie modyfikacji.

**v1.1.1 — aktualne wydanie stabilne:** 97 komend API, protokół 1, natywna DLL v1.1.1 dla Windows x86.

[Pobierz ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.1/ZenGinDevBridge-1.1.1-win32.zip) · [Sumy SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.1/SHA256SUMS-v1.1.1.txt) · [Informacje o wydaniu](RELEASE-NOTES.md#polski-v111)

## Co potrafi DevBridge

| Obszar | Możliwości |
| --- | --- |
| Ruch i walka | Nawigacja po WayNecie z lokalnym omijaniem przeszkód, podążanie, skradanie oraz tryby walki legacy, adaptive i autonomous. |
| Interakcje | Rozmowy, handel, przeszukiwanie zwłok i nieprzytomnych postaci, przenoszenie zawartości skrzyń, wytrychy i dokumenty. |
| Bohater i zapisy | Ekwipunek, właściwości i używanie przedmiotów, powrót z przemiany i wczytanie zapisu po śmierci. |
| Diagnostyka | Dane NPC i plan dnia, warunki dialogów, skrypty Daedalusa, zdarzenia, geometria, kamera, zasoby, dźwięk, czas i pogoda. |
| Testowanie modów | Przygotowanie stanu, asercje, scenariusze i zestawy regresyjne, kontrolowane przywracanie zapisów oraz raporty JSON i Markdown. |

Sprawdź na przykład, czy rozmowa udostępnia właściwą kwestię i aktualizuje dziennik, czy klucz pozwala otworzyć skrzynię i zabrać przedmiot albo czy NPC podąża właściwą trasą. Skutek potwierdź osobnym odczytem stanu.

## Jak to działa?

```text
AI agent / script / application
            ↕  local JSON requests and responses
       ZenGin DevBridge
            ↕  Union API
    Gothic II: Night of the Raven
```

Wtyczka działa w procesie gry. Klient wysyła jedno żądanie naraz przez lokalny katalog wymiany. Agent lub scenariusz wybiera czynności. Połączenie lokalne działa bez serwera MCP, otwartego portu sieciowego i usług chmurowych.

## Szybki start

**Wymagania:** Windows 10 lub nowszy, Gothic II: Noc Kruka x86 i Union. Zweryfikowana konfiguracja to Gothic II 2.6 (fix) z Union 1.0M. Klient podstawowy działa w PowerShell 5.1 lub 7. Do scenariuszy i rozszerzonych narzędzi użyj PowerShell 7.

1. Pobierz i rozpakuj ZIP. Porównaj jego SHA-256 z plikiem sum podanym powyżej.
2. Zamknij grę. Przy aktualizacji zachowaj kopię wcześniejszej DLL i lokalnej konfiguracji.
3. Umieść `ZenGinDevBridge.dll` w `System\Autorun\` instalacji Gothica.
4. Uruchom grę i wczytaj świat. Otwórz PowerShell w rozpakowanej paczce i podaj ścieżkę gry.

```powershell
$gameRoot = 'C:\Games\Gothic II'
$client = '.\client\powershell\Query-DevBridge.ps1'
& $client -GameRoot $gameRoot -Command ping
& $client -GameRoot $gameRoot -Command player_state
```

W `ping` sprawdź `ok`, `plugin_version`, `protocol_version`, `world_ready` i `capabilities`. Przy problemach z połączeniem użyj diagnostyki instalacji. [Przewodnik pierwszego połączenia](docs/API-ACCESSIBILITY.md#pierwsze-połączenie)

## Korzystanie z AI

Podaj Codex, Claude Code lub własnemu agentowi ścieżkę rozpakowanej paczki i lokalnej gry. Poproś o pierwsze odczyty, np. „Sprawdź połączenie z DevBridge i opisz stan bohatera oraz pobliskich NPC. Użyj komend odczytu”.

Agent może dobrać komendę z katalogu, sprawdzić jej parametry i uprawnienia, a potem uruchomić klienta PowerShell. Własny klient może używać tego samego protokołu JSON. Po utracie odpowiedzi mutacji odczytaj stan gry przed kolejnym działaniem. Po wczytaniu zapisu lub zmianie świata wyszukaj obiekty ponownie. [Przewodnik dla agentów i integratorów](docs/API-ACCESSIBILITY.md) · [Katalog API](docs/api-commands.json)

## Automatyczne testowanie modyfikacji

Scenariusz może przygotować stan początkowy, wykonać czynność i sprawdzić jej skutek. Runner obsługuje warunki, asercje, ograniczone oczekiwanie i zestawy testów. Scenariusze działają samodzielnie po uruchomieniu. Zacznij od gotowego przykładu tylko do odczytu.

```powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -GameRoot $gameRoot -SequencePath .\tests\sequences\automated-readonly.json
```

Komendy zmieniające stan wymagają jawnych uprawnień, domyślnie wyłączonych. Włączaj je w izolowanej instalacji z dedykowanym zapisem bazowym. [Automatyzacja i przywracanie zapisów](docs/AUTOMATED-TESTING.md) · [Przygotowanie testów](docs/TEST-SETUP.md)

## Znane ograniczenia

Nawigacja może odmówić dojścia w trudnym terenie, a obrona w walce nie gwarantuje uniknięcia obrażeń. Rozmowa domownika może przerwać korzystanie ze skrzyni. Spadek zapasu powietrza pod wodą, wyszukiwanie przedmiotów przez błędnego ognika i odtwarzanie filmów pozostają niepotwierdzone. Wyniki testów rozróżniają kompilacje DLL i opisują zaakceptowane odstępstwa. [Naprawa zgodności parsera v1.1.1](docs/V1.1.1-PARSER-COMPATIBILITY.md) · [Raport testów v1.1.0](docs/V1.1.0-IMPLEMENTATION-REPORT.md) · [Macierz mechanik](docs/V1.1.0-FEATURE-MATRIX.md)

## Dokumentacja, ZenBridge i współtworzenie

- [Spis dokumentacji](docs/README.md) · [API i konfiguracja](docs/API.md) · [Status utrzymania](docs/ROADMAP.md)
- [Historia zmian](CHANGELOG.md) · [Informacje o wydaniach](RELEASE-NOTES.md) · [Archiwum](docs/archive/README.md)
- ZenBridge to osobny edytor światów Gothic II przeznaczony m.in. dla agentów AI. DevBridge uzupełnia go dostępem do działającej gry. Każde narzędzie działa samodzielnie. [ZenGin ZenBridge](https://github.com/Scammers7531/ZenGin-ZenBridge)
- Projekt jest dostępny na licencji MIT. [Współtworzenie](CONTRIBUTING.md) · [Zgłaszanie luk](SECURITY.md) · [Licencja MIT](LICENSE) · [Noty stron trzecich](THIRD_PARTY_NOTICES.md)

Do kompilacji stabilnej wersji użyj rewizji `git checkout v1.1.1`. Wymagania i polecenia opisuje [przewodnik środowiska programistycznego](docs/DEVELOPMENT-ENVIRONMENT.md).
