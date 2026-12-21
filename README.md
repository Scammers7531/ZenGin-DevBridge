[🇵🇱 Polski](README.md) · [🇬🇧 English](README.en.md)

# ZenGin DevBridge — sterowanie Gothic II przez AI i automatyczne testowanie modów

## Wydanie v0.6.0

ZenGin DevBridge v0.6.0 rozszerza diagnostykę Daedalusa, dialogów, NPC, dziennika i obiektów świata. `script_trace` śledzi wywołania, `visual_diagnostics` udostępnia odczyt wizualny, a `monitor` obserwuje zmienne, NPC i dziennik. API obejmuje 83 komendy i protokół 1. [Walidacja](docs/V0.6.0-EXTENDED-VALIDATION.md) opisuje dowody runtime i ograniczenia.

**Steruj bohaterem Gothic II za pomocą agenta AI, automatyzuj rozgrywkę i testuj modyfikacje.**

*Gothic 2 AI game control and automated mod testing.*

[![Wydanie](https://img.shields.io/github/v/release/Scammers7531/ZenGin-DevBridge?label=wydanie)](https://github.com/Scammers7531/ZenGin-DevBridge/releases/latest) [![Licencja MIT](https://img.shields.io/badge/licencja-MIT-blue)](LICENSE) ![Platforma](https://img.shields.io/badge/Windows-x86-lightgrey)

ZenGin DevBridge to otwartoźródłowy plugin do **Gothic II: Noc Kruka**, dzięki któremu zewnętrzne programy mogą odczytywać dane bezpośrednio z działającej gry i wykonywać w niej określone czynności.

Modder może automatycznie sprawdzić, czy NPC dociera do celu, czy działa przełącznik albo czy skrypt poprawnie zmienia stan świata. Agent AI może odczytać stan bohatera, wyszukać przeciwnika, poruszać się, rozmawiać z postaciami i prowadzić walkę.

**[Pobierz v0.6.0 — Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.0/ZenGinDevBridge-0.6.0-win32.zip)** · [Wszystkie wydania](https://github.com/Scammers7531/ZenGin-DevBridge/releases) · [Sumy kontrolne](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.0/SHA256SUMS-v0.6.0.txt)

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

Macierz v0.5.0 obejmuje 157 PASS, 2 PARTIAL i 0 FAIL. Dowody runtime pochodzą z B5 i ukierunkowanych prób B6. Stan BS_CASTING i pełna równoważność zachowania wszystkich komend pozostają częściowo potwierdzone. Zobacz [macierz](docs/V0.5.0-TEST-COVERAGE.md) i [walidację](docs/V0.5.0-RUNTIME-VALIDATION.md). Pełny zakres potwierdzonych scenariuszy i ograniczeń opisuje [raport testów](docs/TESTBED-STATUS.md).

## Nawigacja v0.5.5

Komenda `player_navigate` zapewnia sterowanie nawigacją z
planowaniem WayNet, lokalnym omijaniem przeszkód i podążaniem za NPC.
Zakres i ograniczenia opisuje [przewodnik nawigacji](docs/NAVIGATION.md).
[Walidacja](docs/V0.5.5-NAVIGATION-VALIDATION.md) obejmuje 20 PASS i 1 PARTIAL.
Podejście do przełącznika za przeszkodą miało ograniczoną powtarzalność.
API obejmuje 81 komend i zachowuje protokół 1. Sterowanie jest domyślnie wyłączone.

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

1. Pobierz i rozpakuj [paczkę v0.6.0](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.0/ZenGinDevBridge-0.6.0-win32.zip).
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

**v0.6.0 — aktualne wydanie stabilne:** 83 komendy API, protokół 1. Rozszerzono diagnostykę skryptów, dialogów, NPC, dziennika i świata. [Walidacja](docs/V0.6.0-EXTENDED-VALIDATION.md) rozróżnia wyniki poszczególnych DLL. Walka i nawigacja zachowują wcześniejsze funkcje; obrona pozostaje eksperymentalna.

**Nowości v0.5.0:** rozszerzone sterowanie ruchem, pływanie, nurkowanie i wynurzanie, podciąganie i drabiny, łuki i kusze, runy i zwoje, nauka u nauczycieli, kowalstwo, alchemia, zamki i interakcje ze światem. Komenda test_setup udostępnia sześć profili testowych; wymaga osobnego uprawnienia. API obejmuje 80 komend i zachowuje protokół 1.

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
git checkout v0.6.0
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
```

Mock sprawdza routing protokołu, nie zastępuje testów w grze. Testy runtime wykonuj wyłącznie w izolowanej instalacji. Dodatkowe przykłady i historyczne wyniki znajdują się w [archiwalnym README](https://github.com/Scammers7531/ZenGin-DevBridge/blob/ebe4f30bccc3e290a4b9bfb4101dae0d762a4fff/README.md).

</details>

## Licencja

Kod projektu jest otwartym oprogramowaniem (open source) na liberalnej licencji [MIT](LICENSE).

Każdy może bezpłatnie korzystać z kodu, kopiować go, modyfikować, rozwijać, tworzyć forki, całkowicie zmieniać przeznaczenie projektu, łączyć go z innym oprogramowaniem oraz publikować, redystrybuować i sprzedawać własne wersje — także w zastosowaniach komercyjnych i zamkniętym oprogramowaniu. Nie trzeba uzyskiwać dodatkowej zgody autora ani publikować własnych zmian. Przy rozpowszechnianiu kodu lub jego istotnych fragmentów należy zachować notę o prawach autorskich i pełną treść licencji MIT.

Nie musisz trzymać się pierwotnej wizji projektu. Zachęcamy do eksperymentów i wykorzystywania tej technologii do własnych celów.

Licencja MIT nie obejmuje cudzych komponentów, znaków graficznych ani zasobów Gothic II; obowiązują ich własne warunki. Szczegóły: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
