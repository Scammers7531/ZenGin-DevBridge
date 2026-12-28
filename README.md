[🇵🇱 Polski](README.md) · [🇬🇧 English](README.en.md)

# ZenGin DevBridge — sterowanie Gothic II przez AI i automatyczne testowanie modów

## v1.1.0 — wydanie stabilne

Pierwsze wydanie funkcjonalnie kompletne obejmuje 97 komend API i zachowuje protokół 1. Dodaje obsługę zwłok, skrzyń, dokumentów, wytrychów, przemian, skradania i wczytywania zapisu po śmierci, a także rozszerzone dane NPC, warunki dialogów, czas i pogodę. [Pobierz Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/ZenGinDevBridge-1.1.0-win32.zip) · [Sumy SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/SHA256SUMS-v1.1.0.txt) · [Komendy](docs/API.md#komendy-dodane-w-v110) · [Macierz](docs/V1.1.0-FEATURE-MATRIX.md) · [Raport testów](docs/V1.1.0-IMPLEMENTATION-REPORT.md)

Testy objęły scenariusze integracyjne, regresje oraz ponad godzinne sesje. Raport zachowuje zaakceptowane ograniczenia: m.in. niepotwierdzone warianty oddechu pod wodą i szukania przez błędnego ognika, ograniczoną powtarzalność świadka kradzieży oraz pominięte pliki filmów. Wyniki poszczególnych DLL są rozróżnione w dokumentacji.

[Katalog, schematy, diagnostyka i przewodnik dla agentów](docs/API-ACCESSIBILITY.md) ułatwiają dostęp do API po stronie klienta.

## v1.0.0 — wcześniejsze wydanie stabilne

Pierwsze pełne stabilne wydanie obejmowało 85 komend API, protokół 1, zaawansowaną nawigację, autonomiczną walkę i automatyczne testowanie Gothic II. Zachowano pierwotne wyniki walidacji oraz zaakceptowane odstępstwa w [raporcie](docs/V1.0.0-VALIDATION.md) i [niezależnym audycie](docs/V1.0.0-FINAL-AUDIT.md).

**Steruj bohaterem Gothic II za pomocą agenta AI, automatyzuj rozgrywkę i testuj modyfikacje.**

*Gothic 2 AI game control and automated mod testing.*

Wersja v0.8.0 rozszerzyła automatyczne testowanie o porównywanie raportów, statystyki, checkpointy i replay. [Przewodnik](docs/ADVANCED-TESTING.md) opisuje wymagania i ograniczenia.

[![Wydanie](https://img.shields.io/github/v/release/Scammers7531/ZenGin-DevBridge?label=wydanie)](https://github.com/Scammers7531/ZenGin-DevBridge/releases/latest) [![Licencja MIT](https://img.shields.io/badge/licencja-MIT-blue)](LICENSE) ![Platforma](https://img.shields.io/badge/Windows-x86-lightgrey) [![CI](https://github.com/Scammers7531/ZenGin-DevBridge/actions/workflows/dev-build.yml/badge.svg?branch=main)](https://github.com/Scammers7531/ZenGin-DevBridge/actions/workflows/dev-build.yml)

ZenGin DevBridge to otwartoźródłowy plugin do **Gothic II: Noc Kruka**, dzięki któremu zewnętrzne programy mogą odczytywać dane bezpośrednio z działającej gry i wykonywać w niej określone czynności.

Modder może automatycznie sprawdzić, czy NPC dociera do celu, czy działa przełącznik albo czy skrypt poprawnie zmienia stan świata. Agent AI może odczytać stan bohatera, wyszukać przeciwnika, poruszać się, rozmawiać z postaciami i prowadzić walkę.

**[Pobierz v1.1.0 — Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/ZenGinDevBridge-1.1.0-win32.zip)** · [Wszystkie wydania](https://github.com/Scammers7531/ZenGin-DevBridge/releases) · [Sumy kontrolne](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/SHA256SUMS-v1.1.0.txt)

[Szybki start](#szybki-start) · [Integracja AI](#korzystanie-z-ai) · [API](docs/API.md) · [Współtworzenie](CONTRIBUTING.md)

## v0.9.5 — wcześniejsze wydanie stabilne

Bohater walczy samodzielnie bronią białą, pięściami, łukiem, kuszą i czarami: `combat_engage` z `tactics:"autonomous"`. W testach wygrał 100 ze 100 walk podstawowych, a v0.9.0 67; w trudnych próbach wygrał 18 z 20. [Przewodnik](docs/AUTONOMOUS-COMBAT.md) · [Walidacja i ograniczenia](docs/V0.9.5-COMBAT-VALIDATION.md)

## v0.9.0 — wydanie stabilne

Nawigacja łączy WayNet z lokalnym wyszukiwaniem, omija ruchome postacie, podąża za NPC i otwiera drzwi, do których bohater ma klucz. Zaliczyła 178 z 187 przypadków zamrożonej macierzy, a v0.8.5 138. Zachowano 85 komend i protokół 1. Handel nie został przetestowany, a wpływ na płynność poniżej 2% nie ma formalnego potwierdzenia. Wspinanie jest eksperymentalne, a nawigacja nie obsługuje drabin. [Przewodnik](docs/NAVIGATION.md) · [Walidacja i znane problemy](docs/V0.9.0-NAVIGATION-VALIDATION.md)

## v0.8.5 — wydanie stabilne

Katalog 85 komend, schematy JSON, kontrola kontraktów w CI i diagnostyka instalacji ułatwiają integrację. Dodano przewodnik dla agentów oraz przykłady Python, PowerShell i JSON. Natywna DLL pozostaje v0.8.0, protokół 1. [Walidacja](docs/V0.8.5-EXTENDED-VALIDATION.md) rozróżnia odpowiedzi, odrzucenia i potwierdzone skutki. Pozostało 118 otwartych wystąpień pól; adapter MCP jest poza zakresem.

## v0.8.0 — wydanie stabilne

Porównania i agregacja raportów, checkpointy oraz replay ułatwiają powtarzanie testów. Wznowienie obejmuje potwierdzone odczyty, a replay wymaga zweryfikowanej bazy. Nie gwarantuje identycznego przebiegu AI. Zachowano 85 komend API i protokół 1. Walidacja wykazała 30 PASS i jeden zamierzony FAIL w każdej z dwóch długich sesji. Pozostałe ograniczenia P2/P3 opisuje raport.

## v0.7.0 — wydanie stabilne

Rozszerzona diagnostyka modeli, animacji, materiałów, kamery, audio i zasobów pomaga badać stan działającego silnika. Nowe komendy `resource_diagnostics` i `audio_diagnostics` oraz rozszerzenia `visual_diagnostics` i `monitor` są opisane w [przewodniku](docs/VISUAL-AUDIO-DIAGNOSTICS.md). Wydanie udostępnia 85 komend i protokół 1, zachowując wcześniejsze 83 komendy. Próbkowanie może pominąć krótkie zdarzenia. Pełna widoczność i słyszalność pozostają niepotwierdzone.

## Do czego służy?

| Dla kogo? | Przykładowe zastosowanie |
| --- | --- |
| Modderzy Gothic II | Testowanie dialogów, zachowania NPC, przejść, kolizji i interaktywnych obiektów. |
| Twórcy agentów AI | Budowanie agenta, który obserwuje grę, podejmuje decyzje i steruje bohaterem. |
| Programiści i testerzy | Pisanie własnych narzędzi, skryptów diagnostycznych oraz powtarzalnych testów rozgrywki. |

## Co potrafi DevBridge?

| Obszar | Możliwości |
| --- | --- |
| ⚔️ Walka | Atakowanie, wybór i zmiana celu, walka z grupami przeciwników, diagnostyka obrażeń. Obrona i uniki są eksperymentalne. |
| 🧭 Ruch i nawigacja | Ruch, obrót, dojście, WayNet, pływanie, nurkowanie, wynurzanie, podciąganie i obsługa drabin. |
| 💬 Dialogi i rozgrywka | Rozmowy z NPC, wybór kwestii, menu oraz obsługa zapisów gry. |
| 🎒 Ekwipunek i handel | Odczyt ekwipunku, używanie i wyposażanie przedmiotów, podnoszenie, wyrzucanie, kupno i sprzedaż. |
| 🔍 Diagnostyka świata | Obiekty, NPC, geometria, kolizje, rutyny, triggery, movery i zmienne skryptów Daedalus. |
| 📷 Kamera | Odczyt i opcjonalne sterowanie kamerą, zapisywanie klatek obrazu. |
| 🧙 Nauka i wytwarzanie | Dialogi nauczycieli, umiejętności, kowalstwo, alchemia, zamki, łuki, kusze, runy i zwoje. |
| 🧪 Automatyzacja | Sekwencje testowe, monitoring, zdarzenia oraz test_setup z sześcioma profilami postaci. |

Nawigacja korzysta z planowania WayNet i lokalnego omijania przeszkód; zobacz [przewodnik](docs/NAVIGATION.md). Historyczne wyniki walidacji i zmiany wersji opisują [informacje o wydaniach](RELEASE-NOTES.md).

## Jak to działa?

```text
AI agent / script / application
            ↕  local JSON requests and responses
       ZenGin DevBridge
            ↕  Union API
    Gothic II: Night of the Raven
```

Plugin działa wewnątrz gry. Zewnętrzny program komunikuje się z nim przez lokalne pliki JSON, zamiast polegać wyłącznie na obrazie ekranu. Nie potrzeba serwera MCP, połączenia z chmurą ani otwartego portu sieciowego. DevBridge nie wysyła telemetrii.

DevBridge sam nie jest modelem AI ani gotowym autonomicznym graczem. Dostarcza warstwę dostępu do gry; decyzje podejmuje zewnętrzny agent lub skrypt.

## Szybki start

**Wymagania:** Windows 10 lub nowszy, Gothic II: Noc Kruka (x86), kompatybilny Union. Zweryfikowana konfiguracja: Gothic II 2.6 (fix) + Union 1.0M. Klient wymaga PowerShell 5.1 lub 7; dodatkowe narzędzia tras, sekwencji i monitoringu wymagają PowerShell 7.

1. Pobierz i rozpakuj [stabilną paczkę v1.1.0](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/ZenGinDevBridge-1.1.0-win32.zip).
2. Zamknij grę, zachowaj kopię konfiguracji Union i ewentualnej poprzedniej DLL.
3. Skopiuj `ZenGinDevBridge.dll` do folderu `System\Autorun\` w katalogu Gothica.
4. Uruchom grę i wczytaj świat. Plugin utworzy katalog wymiany `ZenGinDevBridge\`.
5. Otwórz PowerShell w rozpakowanej paczce. Ustaw własną ścieżkę gry i wykonaj pierwsze odczyty:

```powershell
$client = '.\client\powershell\Query-DevBridge.ps1'
$gameRoot = 'C:\Games\Gothic II'
& $client -GameRoot $gameRoot -Command ping
& $client -GameRoot $gameRoot -Command player_state
```

W odpowiedzi `ping` sprawdź `ok`, `plugin_version`, `protocol_version`, `world_ready` i `capabilities`. Gotowa DLL nie wymaga kompilatora ani instalowania Git.

Przy aktualizacji zamknij grę, zachowaj poprzednią DLL i konfigurację, rozpakuj nową paczkę do osobnego katalogu i podmień DLL w System\Autorun. Sprawdź sumy SHA-256 i wersję przez ping. Uprawnienie allow_test_setup pozostaje domyślnie wyłączone. Zobacz [instrukcję testową](docs/TEST-SETUP.md).

## Korzystanie z AI

Codex, Claude Code lub inny agent z dostępem do lokalnego terminala może używać dołączonego klienta. Na początek wystarczy polecenie:

> Połącz się z DevBridge, sprawdź ping i odczytaj stan bohatera oraz pobliskich NPC. Opisz sytuację w grze, nie zmieniając jej stanu.

Aby umożliwić sterowanie, włącz odpowiednie uprawnienia w lokalnym pliku `ZenGinDevBridge.config.json` i uruchom grę ponownie. Domyślnie operacje zmieniające stan gry są wyłączone. Używaj ich w osobnej instalacji testowej, z kopiami zapisów.

Zobacz [API i konfigurację](docs/API.md#konfiguracja-lokalna) oraz [pełną dokumentację komend](docs/API.md). Klient obsługuje żądania pojedynczo; bezpośredni klient JSON musi przestrzegać protokołu, identyfikatorów i terminów żądań.

## Stan projektu

**v1.1.0 — aktualne wydanie stabilne:** 97 komend API, protokół 1, natywna DLL v1.1.0. Wyniki i zaakceptowane ograniczenia opisują [raport](docs/V1.1.0-IMPLEMENTATION-REPORT.md), [macierz](docs/V1.1.0-FEATURE-MATRIX.md) oraz [audyt](docs/V1.1.0-FUNCTIONAL-AUDIT.md).

Wcześniejsze sekwencje i zestawy testów pozwalają automatyzować scenariusze bez aktywnego modelu AI. Obejmują asercje, ograniczone oczekiwanie, przygotowanie obsługiwanych stanów i przywracanie zapisów oraz raporty JSON i Markdown. `test_setup` obsługuje m.in. gildię oraz globalne wartości int, float i string, w tym elementy tablic i tekst Windows-1250. Zobacz [przewodnik automatyzacji](docs/AUTOMATED-TESTING.md). Walka i nawigacja zachowują wcześniejsze funkcje; obrona pozostaje eksperymentalna.

DevBridge nie gwarantuje wygrania każdej walki, skutecznej obrony ani automatycznego omijania przeszkód. Pełna autonomiczna rozgrywka wymaga zewnętrznego agenta i dalszego rozwoju. Zobacz [informacje o wydaniu](RELEASE-NOTES.md) oraz [plan rozwoju](docs/ROADMAP.md).

## Najczęściej zadawane pytania (FAQ)

### Czy AI może grać w Gothic II?

Tak, zewnętrzny agent AI może korzystać z DevBridge, aby odczytywać stan gry Gothic II: Noc Kruka i sterować bohaterem. Plugin udostępnia ruch, walkę, dialogi i ekwipunek przez lokalne API JSON. Nie jest jednak gotowym botem przechodzącym całą grę samodzielnie.

### Jak sterować Gothic 2 przez sztuczną inteligencję?

Zainstaluj DevBridge według instrukcji szybkiego startu i udostępnij klienta PowerShell agentowi, np. Claude Code lub Codex. Zacznij od poleceń `ping` i `player_state`, a sterowanie włącz świadomie w konfiguracji osobnej instalacji testowej. Nie jest wymagany konkretny model językowy.

### Jak automatycznie testować mody do Gothica?

DevBridge pozwala uruchamiać powtarzalne testy rozgrywki, sprawdzać stan NPC, dialogów, waypointów, triggerów, kolizji i zmiennych Daedalusa oraz porównywać wyniki. Sterowanie walką i nawigacja mają ograniczenia opisane w raporcie testów; nie zastępuje to wszystkich testów wykonywanych przez człowieka.

### Czy DevBridge to edytor map, kompilator modów lub bot oparty na klawiaturze?

Nie. DevBridge jest natywną wtyczką Union dla silnika ZenGin i udostępnia dane oraz polecenia działającej gry. Nie jest edytorem plików ZEN ani narzędziem do kompilowania lub pakowania modów. Nie wymaga polegania wyłącznie na symulowaniu klawiatury czy analizie obrazu.

## Powiązany projekt

[ZenGin ZenBridge](https://github.com/Scammers7531/ZenGin-ZenBridge) to osobny edytor światów Gothic II dla agentów AI, z API do edycji ZEN i podglądem w oryginalnym silniku. ZenBridge służy do tworzenia i edycji świata, a DevBridge do sterowania rozgrywką i testowania modów. Oba projekty można stosować niezależnie.

CI buduje DLL x86 i wykonuje testy przenośne oraz regresyjne klienta; nie uruchamia Gothic II i nie potwierdza rozgrywki. Wyniki w grze opisuje osobno [raport walidacji](docs/V0.6.0-EXTENDED-VALIDATION.md). Zobacz [zasady współtworzenia](CONTRIBUTING.md) i [zgłaszania luk](SECURITY.md).

## Dokumentacja

| Dokument | Zawartość |
| --- | --- |
| [API](docs/API.md) | Komendy, format JSON, konfiguracja i uprawnienia |
| [Informacje o wydaniu](RELEASE-NOTES.md) | Nowości i ograniczenia poszczególnych wersji |
| [Changelog](CHANGELOG.md) | Historia zmian |
| [Walidacja v0.5.0](docs/V0.5.0-TEST-COVERAGE.md) | Macierz i ograniczenia dowodów |
| [Konfiguracja testowa](docs/TEST-SETUP.md) | Profile i zabezpieczenia |
| [Testy](docs/TESTBED-STATUS.md) | Wyniki testów silnika i szczegóły kompilacji |
| [Roadmapa](docs/ROADMAP.md) | Dalszy rozwój i otwarte zagadnienia |

<details>
<summary>Kompilacja ze źródeł</summary>

Wymagane: Visual Studio 2022 C++ Build Tools x86, Windows 10 SDK, CMake 3.24+, Ninja i Git. Poniższe polecenia budują opublikowaną wersję; dostosuj ścieżki narzędzi.

```powershell
git clone --recurse-submodules https://github.com/Scammers7531/ZenGin-DevBridge.git
cd ZenGin-DevBridge
git checkout v1.1.0
git submodule update --init --recursive
.\scripts\build.ps1 `
  -ToolchainRoot 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools' `
  -WindowsSdkRoot 'C:\Program Files (x86)\Windows Kits\10' `
  -CMakePath 'C:\Program Files\CMake\bin\cmake.exe' `
  -NinjaPath 'C:\Program Files\CMake\bin\ninja.exe'
```

Wynik: `build\g2a-release\ZenGinDevBridge.dll`. Skrypt nie instaluje pluginu. Domyślny próg wolnego miejsca to 2 GiB (`DEVBRIDGE_MIN_FREE_GIB`).

```powershell
pwsh -NoProfile -File .\tests\Invoke-MockProtocolTests.ps1
pwsh -NoProfile -File .\tests\Invoke-ClientLockTests.ps1
pwsh -NoProfile -File .\tests\Invoke-ClientRecoveryTests.ps1
```

Mock sprawdza routing protokołu, nie zastępuje testów w grze. Testy runtime wykonuj wyłącznie w izolowanej instalacji. Dodatkowe przykłady i historyczne wyniki znajdują się w [archiwalnym README](https://github.com/Scammers7531/ZenGin-DevBridge/blob/ebe4f30bccc3e290a4b9bfb4101dae0d762a4fff/README.md).

</details>

## Licencja

Kod projektu jest otwartym oprogramowaniem (open source) na liberalnej licencji [MIT](LICENSE).

Każdy może bezpłatnie korzystać z kodu, kopiować go, modyfikować, rozwijać, tworzyć forki, całkowicie zmieniać przeznaczenie projektu, łączyć go z innym oprogramowaniem oraz publikować, redystrybuować i sprzedawać własne wersje — także w zastosowaniach komercyjnych i zamkniętym oprogramowaniu. Nie trzeba uzyskiwać dodatkowej zgody autora ani publikować własnych zmian. Przy rozpowszechnianiu kodu lub jego istotnych fragmentów należy zachować notę o prawach autorskich i pełną treść licencji MIT.

Nie musisz trzymać się pierwotnej wizji projektu. Zachęcamy do eksperymentów i wykorzystywania tej technologii do własnych celów.

Licencja MIT nie obejmuje cudzych komponentów, znaków graficznych ani zasobów Gothic II; obowiązują ich własne warunki. Szczegóły: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
