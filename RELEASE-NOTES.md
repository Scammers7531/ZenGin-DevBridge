[🇵🇱 Polski](#polski-v111) | [🇬🇧 English](RELEASE-NOTES.en.md#english-v111)

<a id="polski-v111"></a>

## v1.1.1 — stabilne wydanie naprawcze

**Windows x86 · natywna DLL 1.1.1 · protokół 1 · 97 komend**

Poprawka dla modów z bibliotekami skryptowymi Ikarus i LeGo. W v1.1.0 gra zamykała się przy uruchamianiu świata lub wczytywaniu zapisu takiego moda, nawet przy wyłączonych uprawnieniach. Powodem był stały hook interpretera skryptów, potrzebny tylko do `script_trace`.

Hook powstaje teraz dopiero podczas śledzenia i nie przeszkadza tym bibliotekom. Śledzenie funkcji działa także w modach. Komendy, uprawnienia i klienty pozostają bez zmian, więc wystarczy podmienić DLL. Testy potwierdziły uruchamianie GO3 oraz podstawowej gry Gothic II: Noc Kruka; sprawdzono jedną modyfikację korzystającą z Ikarusa i LeGo 2.3.2, co nie oznacza uniwersalnej zgodności z każdym modem.

[Pobierz paczkę Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.1/ZenGinDevBridge-1.1.1-win32.zip) · [Sumy SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.1/SHA256SUMS-v1.1.1.txt)

[Raport przyczyny i testów](docs/V1.1.1-PARSER-COMPATIBILITY.md) · [Lista zmian](CHANGELOG.md)

<a id="polski-v110"></a>

## v1.1.0 — wydanie stabilne

**Windows x86 · natywna DLL 1.1.0 · protokół 1 · 97 komend**

Agent może przejść podstawowe czynności gracza bez klawiatury. Bohater przeszukuje zwłoki i skrzynie, czyta i zamyka listy, mapy i księgi, używa wytrychów, wraca z przemiany w zwierzę, dobija nieprzytomnych, skrada się i wczytuje zapis po śmierci. Twórcy modów odczytują czas, pogodę, plan dnia, pełny ekwipunek i nastawienie NPC, właściwości przedmiotów, ustawienia gry oraz warunki dialogów.

Dotychczasowe klienty protokołu 1 działają bez zmian. Uwagi wymagają nowe odmowy: `npc_interact` dla zwłok, interakcje z gotową bronią, ruch przy otwartym oknie i menu gry nad otwartą skrzynią lub listem. `inventory_equip` nie zdejmuje już założonego przedmiotu.

Nowe uprawnienie `allow_script_conditions` jest domyślnie wyłączone. Pozwala sprawdzać warunki dialogów, a to uruchamia skrypty moda.

[Pobierz paczkę Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/ZenGinDevBridge-1.1.0-win32.zip) · [Sumy SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/SHA256SUMS-v1.1.0.txt)

[Komendy](docs/API.md#komendy-dodane-w-v110) · [Raport testów](docs/V1.1.0-IMPLEMENTATION-REPORT.md) · [Macierz mechanik](docs/V1.1.0-FEATURE-MATRIX.md) · [Lista zmian](CHANGELOG.md)

<a id="polski-v100"></a>

## v1.0.0 — Stable Release

**Windows x86 · natywna DLL 1.0.0 · protokół 1 · 85 komend**

[Pobierz paczkę](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/ZenGinDevBridge-1.0.0-win32.zip) · [Sumy SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/SHA256SUMS-v1.0.0.txt)

Wydanie stabilizacyjne po niezależnym audycie. Nie dodaje komend i nie zmienia taktyki walki ani algorytmów nawigacji. Usuwa błędy, przez które zmiana stanu mogła wykonać się dwa razy albo klient mógł uznać nieznany wynik za potwierdzony. Mikstury i żywność działają teraz tak jak w ekwipunku gry, a rozmowa po handlu się nie zatrzymuje.

Dotychczasowe klienty protokołu 1 działają bez zmian. Dwie rzeczy mogą wymagać uwagi: uchwyty `vob_id` tracą ważność także po wczytaniu zapisu i ponownym uruchomieniu gry, a każda odmowa ma teraz `error_code`.

[Rejestr napraw](docs/archive/v1.0.0/V1.0.0-STABILIZATION.md) · [Walidacja i ograniczenia](docs/archive/v1.0.0/V1.0.0-VALIDATION.md) · [Niezależny audyt](docs/archive/v1.0.0/V1.0.0-FINAL-AUDIT.md) · [Lista zmian](CHANGELOG.md)

<a id="polski-v095"></a>

## v0.9.5 — wydanie stabilne

**Windows x86 · natywna DLL 0.9.5 · protokół 1 · 85 komend**

Bohater potrafi walczyć samodzielnie: `combat_engage` z `tactics:"autonomous"` atakuje, paruje, odskakuje i kontratakuje, a do tego strzela z łuku i kuszy oraz rzuca czary. Wszystkie trafienia rozlicza silnik gry. Wymaga `allow_combat_control:true` i okna gry na pierwszym planie. Dotychczasowe tryby pozostają bez zmian.

W zamrożonej macierzy bohater wygrał 100 ze 100 walk podstawowych, a w v0.9.0 67, i otrzymywał o 85% mniej obrażeń. Z 20 walk celowo nierównych wygrał 18. Wersja przeszła 70-minutowy test stabilności. [Walidacja i ograniczenia](docs/archive/v0.9.5/V0.9.5-COMBAT-VALIDATION.md) · [Przewodnik](docs/AUTONOMOUS-COMBAT.md)

Wygrana nie jest gwarantowana. Testy wykonano na jednym komputerze, w świecie NEWWORLD, a z czarów sprawdzono ognistą i lodową strzałę. Handlu nie przetestowano.

SHA-256 DLL `2D9B68A25F7DF890DE50505412C6C390F11FB7945CD902B3B98BDC537DC63D4F`.

[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.9.5/ZenGinDevBridge-0.9.5-win32.zip) · [Sumy SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.9.5/SHA256SUMS-v0.9.5.txt)

<a id="polski-v090"></a>

## v0.9.0 — wydanie stabilne

**Windows x86 · natywna DLL 0.9.0 · protokół 1 · 85 komend**

Nawigacja autonomiczna łączy WayNet z lokalnym wyszukiwaniem. Omija ruchome postacie, otwiera drzwi, do których bohater ma klucz, i bezpiecznie odrzuca cele nieosiągalne. Wymaga `allow_player_control:true`, a otwieranie drzwi także `allow_world_interactions`. Wspinanie na krawędzie jest eksperymentalne.

Wersja zaliczyła 178 z 187 przypadków zamrożonej macierzy, a v0.8.5 138. Przeszła 66-minutową sesję stabilności. Drabiny, skoki przez przepaście i ruchome platformy pozostają poza zakresem. [Walidacja i ograniczenia](docs/archive/v0.9.0/V0.9.0-NAVIGATION-VALIDATION.md) · [Przewodnik](docs/NAVIGATION.md)

Handel nie został przetestowany w tej wersji, a jego kod nie zmienił się od v0.8.5. Wpływ na płynność poniżej 2% nie ma formalnego potwierdzenia. Testy wykonano na jednym komputerze, w świecie NEWWORLD.

Znane problemy: `inventory_use` nie zużywa mikstury leczniczej, tak samo jak w v0.8.5. Liczba uchwytów procesu rośnie o trzy na każde wczytanie świata, a przyczyny nie ustalono. Przy ciasnym starcie wybór objazdu może trwać kilkanaście sekund.

[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.9.0/ZenGinDevBridge-0.9.0-win32.zip) · [Sumy](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.9.0/SHA256SUMS-v0.9.0.txt)

SHA-256 DLL `6FD3889BD125E0643014FCB26A60083073908C4D59EFB3D023D1670EBF161CDD`. Sumę ZIP podaje plik z sumami.

<a id="polski-v085"></a>

## v0.8.5 — wydanie stabilne

**Windows x86 · dystrybucja 0.8.5 · natywna DLL 0.8.0 · protokół 1 · 85 komend**

Katalog 85 komend, schematy JSON, kontrola kontraktów w CI i diagnostyka instalacji ułatwiają integrację. Dodano przewodnik agentów oraz przykłady Python, PowerShell i JSON. Natywna DLL jest identyczna z v0.8.0.

W Gothic II wywołano 85 komend. 53 zwróciły poprawną odpowiedź, 45 miało kontrolowane odrzucenia, częściowo w tych samych komendach. Nie potwierdzono wszystkich skutków i wariantów. Test nowego użytkownika przeszedł. P2 obejmuje 118 otwartych wystąpień pól odpowiedzi i niepotwierdzone warianty. Adapter MCP pozostaje poza zakresem P3.

[Raport](docs/archive/v0.8.5/V0.8.5-EXTENDED-VALIDATION.md) · [Macierz](docs/archive/v0.8.5/V0.8.5-API-MATRIX.md) · [ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.8.5/ZenGinDevBridge-0.8.5-win32.zip) · [Sumy](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.8.5/SHA256SUMS-v0.8.5.txt)

SHA-256 DLL `B6EAED634E0B3DF07DFB5E8752F6E9169AA7B17349DA65ACBC72051F15E2BE42` · ZIP `81C4438DD39821399A83D4A014B86B51747A3415058D199D16A04762C29D68BD`.

<a id="polski-v080"></a>
## v0.8.0 — wydanie stabilne

Rozszerzono porównywanie raportów, agregację prób, checkpointy i replay z przywracaniem zapisu bazowego. Narzędzia korzystają z 85 komend API i protokołu 1. Checkpointy wznawiają wyłącznie zweryfikowane odczyty. Replay nie gwarantuje identycznego przebiegu AI ani pełnego stanu świata. [Przewodnik](docs/ADVANCED-TESTING.md) · [Walidacja](docs/archive/v0.8.0/V0.8.0-VALIDATION.md) · [Rozszerzona walidacja](docs/archive/v0.8.0/V0.8.0-EXTENDED-VALIDATION.md)

Walidacja objęła dwie sesje po 31 prób, każda z 30 PASS i jednym zamierzonym FAIL. Pozostały ograniczenia P2/P3, w tym zmienność opóźnień IPC i częściowy dowód runtime dla osobnych wpisów tej samej instancji przedmiotu.

<a id="polski-v070"></a>
## v0.7.0 — wydanie stabilne

**Windows x86 · protokół 1 · 85 komend API**

Rozszerzono inspekcję modeli, animacji, tekstur, materiałów, efektów, świateł i projekcji względem kamery. Nowe komendy `audio_diagnostics` i `resource_diagnostics` udostępniają próbki aktywnego audio i muzyki oraz dostępność zasobów VDFS. Monitor obsługuje ograniczoną obserwację zmian audiowizualnych i automatyczne scenariusze diagnostyczne.

Poprawiono niezależne odciski bazowe slotów zapisów. Zabezpieczono niejednoznaczne odkładanie przedmiotów po potwierdzonym błędzie dostępu silnika. Lokalna migawka hooka, pompy i pracowników IPC pomaga diagnozować utratę responsywności.

Zachowano wcześniejsze 83 komendy. W grze potwierdzono sześć powiązanych przebiegów wizualnych i dialogowych oraz około 20 minut pomiarów. W długiej fazie średni czas klatki wyniósł 16,6357 ms, bez istotnej regresji płynności w zmierzonych warunkach. Próbkowanie może pomijać krótkie zdarzenia. Pełna widoczność, słyszalność i odzyskanie gry po dowolnym zawieszeniu pozostają niepotwierdzone. Nie ustalono jednej przyczyny wszystkich historycznych przypadków zmniejszenia okna.

[Przewodnik](docs/VISUAL-AUDIO-DIAGNOSTICS.md) · [Walidacja](docs/archive/v0.7.0/V0.7.0-EXTENDED-VALIDATION.md) · [ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.7.0/ZenGinDevBridge-0.7.0-win32.zip) · [Sumy](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.7.0/SHA256SUMS-v0.7.0.txt)

SHA-256 DLL `40A14896D5B67314096A58848BA0CEA2A6DCD002C9B1EA46D6020BF285DC591C` · ZIP `E34B3C5FA17D2F96AF8DC84B8175B7EDCD0D1D5CEFF1C28D3F44D937C9BBE8B8`.

<a id="polski-v065"></a>
## v0.6.5 — wydanie stabilne

**Windows x86 · protokół 1 · 83 komendy API**

- Powtarzalne sekwencje i zestawy testów z asercjami, ograniczonym oczekiwaniem, anulowaniem i odtwarzaniem zapisu bazowego.
- Rozszerzone przygotowanie gildii i zapisywalnych globalnych wartości Daedalusa. Operacje zmieniające stan wymagają jawnej zgody.
- [Rozszerzona walidacja](docs/archive/v0.6.5/V0.6.5-EXTENDED-VALIDATION.md) rozdziela wyniki z gry od testów automatycznych. Odtwarzanie pojedynczych wartości nie gwarantuje odtworzenia całej fabuły.

[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.5/ZenGinDevBridge-0.6.5-win32.zip) · [Sumy](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.5/SHA256SUMS-v0.6.5.txt)

SHA-256 DLL B9 `8DC0BA8DFDC41AC3EF7354D2F74157A08A1226F2598728CED1DA7DEEB8C1148D`.

---

<a id="polski-v060"></a>
## v0.6.0 — wydanie stabilne

**Windows x86 · protokół 1 · 83 komendy API**

- `script_trace` śledzi wywołania Daedalusa z ograniczonym buforem i filtrami. `visual_diagnostics` udostępnia inspekcję i ograniczony skan obiektów.
- `monitor` obserwuje zmienne, elementy tablic, stany NPC i dziennik. Rozszerzono metadane dialogów i przepływ diagnostyki zadań.
- Zdarzenia obejmują zmiany obserwowanych stanów i zmiennych oraz callbacki CodeMaster, triggerów i moverów. Poprawiono odczyt slotów CodeMaster bez wymaganej kolejności, potwierdzenie wyjścia i obsługę uchwytów.
- Zachowano wcześniejsze funkcje walki i nawigacji. Operacje zmieniające stan wymagają odpowiednich uprawnień, domyślnie wyłączonych.

[Rozszerzona walidacja](docs/archive/v0.6.0/V0.6.0-EXTENDED-VALIDATION.md) rozróżnia wyniki poszczególnych DLL. W Gothic II potwierdzono dwa wejścia CodeMastera, wywołanie listy i ruch obu moverów. Pełnego efektu scenariusza farmy nie potwierdzono. Próbki mogą pomijać krótkie stany, inspekcja dialogów nie wykonuje warunków, a porównanie API obejmuje wybrane zachowania runtime.

[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.0/ZenGinDevBridge-0.6.0-win32.zip) · [Sumy](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.0/SHA256SUMS-v0.6.0.txt)

SHA-256 DLL `C1F52CE7AFEED750115BC4783FC9109B0E3E49879B293003ACA62E1C5CB8D16B`.

<a id="polski-v055"></a>
# ZenGin DevBridge v0.5.5

**Wydanie stabilne · Windows x86 · protokół 1 · 81 komend API**

Nawigacja `player_navigate` obsługuje trasy WayNet, lokalne omijanie przeszkód,
podążanie i podejście do obiektów. Protokół 1 zachowuje 80 wcześniejszych
komend i dodaje jedną, łącznie 81. Sterowanie jest domyślnie wyłączone.

[Walidacja](docs/archive/v0.5.5/V0.5.5-NAVIGATION-VALIDATION.md) obejmuje 20 PASS i 1 PARTIAL.
Dwa z trzech podejść do przełącznika zakończyły się interakcją. Trzecie
bezpiecznie zwolniło wejście. Nie każda droga zostanie odnaleziona.
Szczegóły opisuje [przewodnik nawigacji](docs/NAVIGATION.md).

DLL x86 ma SHA-256 `AC764E066859B41EBBDBA48E8551F4FB2BB7B69367DC9E881048D5EA5D25EAA6`.
[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.5.5/ZenGinDevBridge-0.5.5-win32.zip) · [Sumy](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.5.5/SHA256SUMS-v0.5.5.txt)

---

[🇵🇱 Polski](#polski-v050) | [🇬🇧 English](RELEASE-NOTES.en.md)

<a id="polski-v050"></a>
# ZenGin DevBridge v0.5.0

**Wydanie stabilne · Windows x86 · protokół 1 · 80 komend API**

## Nowości

- Rozszerzone sterowanie ruchem, pływaniem, nurkowaniem, wynurzaniem, podciąganiem i drabinami.
- Obsługa łuków, kusz, run i zwojów oraz obserwacja amunicji, many i skutków.
- Interakcje z nauczycielami, nauka umiejętności, kowalstwo, alchemia i otwieranie zamków.
- Rozszerzone interakcje ze światem i diagnostyka ruchu.
- Domyślnie wyłączona komenda test_setup oraz sześć profili postaci. Zachowano 79 wcześniejszych nazw i protokół 1.
- Zachowano kontroler walki v0.4.5. Obrona, parowanie i uniki pozostają eksperymentalne.

## Walidacja i ograniczenia

Macierz obejmuje 159 wymagań, w tym 157 PASS, 2 PARTIAL i 0 FAIL. Dowody pochodzą z B5 i ukierunkowanych prób B6. Efekty magii i zużycie many potwierdzono, ale nie uchwycono BS_CASTING. Porównano 78 żądań v0.4.5 i B6, w tym odmowy i walidację. Pełnej równoważności wszystkich zachowań nie potwierdzono. Krótkie benchmarki wykazały podobne czasy klatek, nieco wyższy koszt obsługi IPC w B6 i zmienne opóźnienia klienta.

[Macierz](docs/archive/v0.5.0/V0.5.0-TEST-COVERAGE.md) · [Walidacja](docs/archive/v0.5.0/V0.5.0-RUNTIME-VALIDATION.md) · [Instalacja](README.md#szybki-start) · [ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.5.0/ZenGinDevBridge-0.5.0-win32.zip) · [Sumy](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.5.0/SHA256SUMS-v0.5.0.txt)

SHA-256 DLL B6 CE7D0EED7F54734DC81345C89FFB8E678A468D7C7874E8157F5402C0C406DDA2.

---

[🇵🇱 Polski](#polski-v045) | [🇬🇧 English](RELEASE-NOTES.en.md)
<a id="polski-v045"></a>
# ZenGin DevBridge v0.4.5

**Wydanie publiczne · Windows x86 · protokół 1 · 79 komend API**

## Zmiany

- Kontroler adaptive obsługuje grupy przeciwników, zmianę celu, odzyskiwanie inicjatywy i podstawowe działania obronne. Tryb legacy pozostaje dostępny.
- Rozszerzono obserwację obrażeń, stanów walki i czasu pracy pluginu. Obsługę plików przeniesiono poza główny wątek gry, zachowując wywołania ZenGin na wątku gry.
- Poprawiono wznowienie oceny sytuacji po zgłoszeniu uniku oraz rozróżnianie zakończenia pojedynku i walki grupowej.
- Zachowano nazwy 79 komend v0.4.0 i protokół 1. Nowe pola diagnostyczne są dodatkami do odpowiedzi.

## Ograniczenia

Adaptive jest eksperymentalny. Skuteczność blokowania, parowania i uników zależy od stanu animacji i nie została potwierdzona we wszystkich sytuacjach. Nawigacja zależy od geometrii świata i WayNetu. Natywny strafing pozostaje niepotwierdzony, dostępny jest fallback. Wyniki testów dotyczą wskazanych kompilacji i warunków.

## Wyniki i ograniczenia v0.4.5

W izolowanym Gothic II przetestowano DLL wskazaną poniżej. W kontrolowanych próbach grupy dwóch i trzech śmiertelnych bandytów pokonano po dwa razy. Przy grupie trzech limit 25 s przerywał walkę po pokonaniu dwóch, a limit 45 s pozwolił ukończyć obie próby. To próby ze sterowanym przygotowaniem sceny.

Silny śmiertelny NPC dał mieszane wyniki. Z bohaterem o 300 HP i sile 60 jedna próba zakończyła się zwycięstwem, a druga przez `no_progress`. Dwie dalsze próby zablokował stan gry. Nie potwierdzono niezawodnej skuteczności przeciwko silnym NPC.

Blokowanie, parowanie i uniki pozostają eksperymentalne. Nie potwierdzono ich niezawodnego działania. Nawigacja zależy od geometrii i WayNetu, a natywny strafing pozostaje niepotwierdzony. W zapisanych decyzjach nie zaobserwowano `weapon_not_ready`. Szczegóły znajdują się w [raporcie testbedu](docs/archive/testbed/TESTBED-STATUS.md).
## Kompilacja wydania

SHA-256 DLL x86 Release `FC889DF90B0ADA0A8315AD0110D08CB48B45D33A9062273396E742A68535CD1D`. Instalację i konfigurację opisuje [README.md](README.md). Pozostałe prace są w [planie rozwoju](docs/ROADMAP.md).

---
[🇵🇱 Polski](#polski-v040) | [🇬🇧 English](#english-v040)

<a id="polski-v040"></a>
# ZenGin DevBridge v0.4.0

**Wydanie publiczne · Windows x86 · protokół 1 · 79 komend API**

## Zakres zmian

- Zachowano wszystkie 57 komend v0.3.0 i dodano 22 nowe: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search` i `trigger_inspect`.
- Dodano lokalny, ograniczony runner sekwencji testowych oraz cztery uniwersalne fixtures. Mutujące sekwencje wymagają `-AllowMutations`, nie można automatycznie ponawiać ich kroków, a asercje i warunki rozróżniają błąd testowanej funkcji od problemu transportu.
- Dodano `Invoke-DevBridgeRoute.ps1`, który łączy trasę WayNetu z kolejnymi próbami `player_walk_to`, oraz pasywny `Watch-DevBridgeSession.ps1` do obserwacji wskazanego procesu i znacznika pluginu.
- Bufor zdarzeń raportuje teraz hook `oCNpc::OnDamage`, próby i wyniki wejść bojowych oraz próbkowane zmiany ekwipunku i wyposażenia. Pojemność wynosi 32–2048 wpisów, domyślnie 256.
- Nowe operacje zmieniające stan są chronione przez domyślnie wyłączone `allow_combat_control` lub istniejące `allow_world_interactions`.

## Weryfikacja wydania 897E0102

- Bieżąca DLL x86 Release `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`, build zakończony kodem 0; API pozostaje na poziomie 79 komend, protokół 1. Mock protokołu potwierdza routing 79/79 nazw, nie wykonanie semantyczne wszystkich komend.
- W izolowanym Gothicu kontroler walki pokonał `YGOBBO_GREEN`: HP celu 20→0, cztery potwierdzone zdarzenia obrażeń, pięć prób, HP gracza 40/40 i `input_released:true`. Anulowanie kontrolera PASS 6/6 przerwało walkę przed atakiem; oddzielny timeout 5 s zakończył się `timed_out` i zwolnieniem sterowania. Parowanie i uniki pozostają eksperymentalne.
- Handel na tej DLL: sekwencja kupna/sprzedaży Orlana PASS 23/23 z zatwierdzonymi transakcjami. Odrębny test potwierdził `trade_cancel`, rollback zakupu strzały, przywrócenie złota oraz zdarzenie `trade.transfer_rollback` z `confirmed:true`. Dalszy transfer bez ponownego otwarcia zamkniętego widoku został odrzucony; nie jest to dowód aktywnego handlu po anulowaniu. Wyposażenie PASS 7/7 (15 894 ms), drop/pickup PASS 5/5 (18 296 ms, przedmiot znaleziony jako `w2-v2`, ekwipunek 1→0→1).
- Trasa do touchplate’u PASS 23/23 segmenty, 9 430,636 jednostki, 78 214 ms; bez teleportacji, każdy segment `target_reached` i `input_released:true`. Osobna zdrowa trasa 4/4 również przeszła. Interakcja z `w2-v19` uruchomiła mover `EVT_XARDAS_SECRET_01` z `closed` do `open`, keyframe 0→1; odnotowano callbacki moba/movera. Pomocnicza próba z limitem 8 s zakończyła się `movement_timeout` na końcowym segmencie; wejście zwolniono. To za krótki budżet tej ścieżki, nie dowód ukończenia odcinka.
- Fallback strafingu na tej samej dokładnej DLL przesunął gracza w lewo 129,107 jednostki (rzut boczny −128,916) i w prawo 127,883 (+127,693) przy 250 ms na stronę. `lateral_heading_forward` zwrócił w obu kierunkach przywróconą orientację, zwolnione wejście, zgodny świat i 40/40 HP; kolejny ping przeszedł. Natywne wejścia `GAME_STRAFELEFT/RIGHT` nie są potwierdzone.
- Pięć próbek Xardasa dało cztery filtrowalne zdarzenia przejścia podstanu; akcja i rutyna pozostały stałe, więc nie jest to pełna diagnostyka dynamicznego AI. Filtr zdarzeń zwrócił oczekiwane wpisy, a ring 32 wpisów zgłosił `overflow:true`, `dropped_total:54`. Dwa runtime watchera na tej DLL potwierdziły sondy API, koniec procesu i ładowanie: w sesji ładowania slotu 10 raport miał 23 wiersze (14 running, 8 loading/transition, 1 exit); jedna sonda ping przekroczyła termin po 6 264 ms, po czym API odzyskało odpowiedzi, a `save_status` potwierdził ładowanie po 20 024 ms. Timeout podczas loading nie potwierdza zawieszenia gry. Nie dostarczono źródła zewnętrznych logów live, a CodeMaster i inne rodziny triggerów nie zostały uruchomione.
- Walidacja helpera tras PASS 8/8; mocki watchera i runnera sekwencji zakończyły się PASS. Runtime `-CancelFile` PASS na sekwencji tylko odczytującej; oddzielny ping po anulowaniu przeszedł. Death/stuck/unconscious z helpera to fixture’y, nie wywołane awarie w Gothicu.
- Benchmark bezczynności względem kontroli bez pluginu: po dwa świeże przebiegi każdej konfiguracji, po takim samym 15-sekundowym rozgrzaniu i 15-sekundowym pomiarze. Średnie CPU Gothica: 3,23% bez pluginu, 2,78% z DLL 897E0102 (−0,44 p.p.; krótkiego pomiaru nie należy interpretować jako spadku obciążenia). Średnia pamięć prywatna: ok. 207,7 MiB bez pluginu i 213,0 MiB z pluginem (+5,3 MiB). FPS i czas klatki nie były dostępne.
- Faza odczytów i eventów na tej samej DLL: 45 wywołań read-only i 45 podczas rejestrowania zdarzeń, 90/90 poprawnych; mediana wywołania klienta 1 188/1 174 ms, p95 3 879–5 946 ms, przepustowość 0,51–0,63/s. Czasy obejmują uruchamianie klienta PowerShell i protokół plikowy, nie tylko plugin. CPU gry 2,08%/1,84%, bufor capacity 256: jedno zdarzenie, bez strat.
- Faza aktywnego kontrolera na dokładnej DLL: rzeczywisty `combat_engage` pokonał `YGOBBO_GREEN` (20→0 HP, 4 potwierdzone trafienia, 7 prób, bohater 40/40 HP, sterowanie zwolnione), wraz z 23 odczytami `combat_status`. Okno 33,096 s; CPU procesu gry 8,71% logicznych procesorów; working set 463,4–471,1 MiB; pamięć prywatna 465,5–475,2 MiB; 39 wątków, do 44 942 uchwytów. To jeden pomiar załadowanego świata, bez porównania walki bez pluginu.
- Przy sprzątaniu benchmarku odtworzono kopie bieżącego zapisu z nietkniętego własnego slotu 10 po potwierdzeniu zgodności ich wcześniejszych sum SHA; wszystkie 66 plików zachowały oczekiwane hashe. Przywrócono bazową DLL/config/System DLL i zamknięto własny proces.
- Pomiary i runtime dotyczą wyłącznie powyższej DLL. Końcowa paczka wydania ma 43 pozycje; jej manifest weryfikuje sumy każdego pliku, a dokładne archiwum zainstalowano w izolowanym Gothicu. Hash spakowanej DLL zgadzał się, wszystkie 10 skryptów PowerShell i 10 sekwencji JSON z paczki przeszło parsowanie, sekwencja diagnostyczna przeszła `-ValidateOnly`, a gra zwróciła `ping`, `MENU_MAIN` i końcowy `ping` przy wyłączonych uprawnieniach mutujących. Paczka została opublikowana jako wydanie v0.4.0; nie wdrożono jej do GO3 ani GO3 DEV.

## Szczegóły weryfikacji wcześniejszych kompilacji

Poniższe zapisy zachowują statusy z checkpointów sprzed publikacji. Wzmianki o lokalnych lub nieopublikowanych kandydatach odnoszą się wyłącznie do tych historycznych kompilacji.

- Poprzedni lokalny kandydat x86 Release: build `57170021`, SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. Poniższe wyniki pozostają przypisane do jawnie podanych kompilacji, nie do bieżącej DLL `897E0102`.
- Na tej samej dokładnej DLL test equipment-change.pl.json przeszedł 7/7 w 15 371 ms, potwierdzając equip/draw/sheath/unequip i stan końcowy. Lokalna sekwencja drop/pickup przeszła 5/5 w 12 997 ms: jeden sztylet został zrzucony (ekwipunek 1→0), odnaleziony jako VOb w2-v2 w odległości 107,300 i podniesiony (0→1), co potwierdził odczyt ekwipunku. Wyszukiwanie zwróciło właściwy przedmiot, ale skan ucięto po 22 144 z 23 695 węzłów; nie potwierdza pełnego skanu świata. Wszystkie 60 zapisów zachowały SHA-256, nie wykonano zapisu. Nie zmieniono DLL ani komend API.
- Na tej dokładnej DLL rzeczywista sekwencja handlu Orlanem przeszła 23/23 kroki w 58 547 ms. Sprzedaż sztyletu została zatwierdzona (ekwipunek 1→0, złoto 0→1), następnie zatwierdzono kupno jednej strzały (zapas NPC 21→20, ekwipunek 0→1, złoto 1→0); `trade.transaction_confirmed`, końcowy odczyt jednej strzały oraz ping potwierdziły wynik. Zapis `slot10` i wszystkie 60 istniejących zapisów pozostały bez zmian. Do ustawienia odległości od Orlana użyto `oCNpc::BeamTo` (18 512,807 jednostki); rozmowa i transakcje przeszły normalną ścieżką gry. To nie jest dowód sprzedaży/kupna na każdej konfiguracji handlarza.
- Na dokładnej DLL `57170021` rzeczywista trasa Gothica `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01` zakończyła się 4/4 segmentami. Po zmianie klienta tę trasę uruchomiono bez nadpisywania `DurationMs`: 3 583,468 jednostki ruchu, 38 059 ms, ostatni odcinek 10 940 ms, HP40/40, wszystkie wejścia zwolnione. Wcześniejsza próba z 8 000 ms na tej samej trasie zatrzymała się na ostatnim segmencie po `movement_timeout`, z dystansem 514,589 do celu; przy 15 000 ms pierwszy kontrolny przebieg końcowy odcinek trwał 11 022 ms. Automatyczna walidacja helpera przeszła 7/7. Filtrowanie eventów, overflow capacity32 (7 utraconych, 32 zachowane), wyszukanie 130 triggerów/2 moverów, inspekcja Xardasa i pasywne inspekcje triggerów/movera działały. Nie aktywowano triggera/movera ani nie potwierdzono przejścia AI. Jest to zakres bieżących wyników; poniższe transakcje, CodeMaster i pozostałe runtime przypisane są jawnie do wcześniejszych buildów `8D79A7F7` lub `6DAC53FE`.
- Na wcześniejszym buildzie `8D79A7F7` pasywna inspekcja CodeMastera w Gothicu zwróciła trzy skonfigurowane przełączniki z rozwiązanymi referencjami VObów, licznik aktywacji 0, prawidłowy filtr zdarzeń i overflow 7 wpisów przy pojemności 32. Nie uruchomiono triggera ani movera. Sekwencja handlu Orlana na tym samym SHA przeszła 23/23 w 55 243 ms: sprzedaż sztyletu zmieniła ekwipunek 1→0 i złoto 0→1, a zakup strzały zapas NPC 21→20, ekwipunek 0→1 i złoto 1→0; zdarzenie transakcji oraz kolejny ping potwierdziły wynik. Pozostałe poniższe wyniki runtime dotyczą builda `6DAC53FE` i nie są przypisywane aktualnemu SHA.
- Rzeczywisty runtime B/F na slocie 10: sekwencja z Orlanem PASS 23/23 (69,111 ms); sprzedaż sztyletu zatwierdzona (ekwipunek 1→0, złoto 0→1), zakup strzały zatwierdzony (stan NPC 21→20, gracz 0→1, złoto 1→0). `dialogue_advance` przetworzył 1 klatkę AI, zwolnił wejście i potwierdził zmianę tekstu. Oddzielne przebiegi na tej DLL potwierdziły `item_drop`/`item_pickup` 1→0→1 i cykl equip/draw/sheath/unequip 7/7. Zapisów gry nie zmieniono.
- Rzeczywisty runtime E: trasa WayNet 18/18 do touchplate’u, zwykła interakcja `GAME_ACTION`, potwierdzony switch 0/0→1/1 i pełna droga powiązanego movera `closed`→`open`, keyframe 0→1. Zarejestrowano `world.mover_callback`; `world.trigger_callback` nie wystąpił w tym scenariuszu, a hooków CodeMaster nie uznaje się za potwierdzone runtime.
- Rzeczywisty runtime G: jedno zlecenie wieloodcinkowe 4/4 `target_reached`, ze sprawdzeniem stanu gracza po każdym odcinku; 3,478.447 jednostki łącznie, bez teleportacji, obrażeń ani walki. Walidator wykrywania śmierci PASS 3/3 (symulowane gałęzie śmierci i zdrowy przypadek).
- Rzeczywisty runtime D/C: filtrowanie dokładnego typu i bufor capacity 32 potwierdzone; po przepełnieniu pozostały 32 wpisy, `dropped_total:44`, `overflow:true`. Dwa odczyty Xardasa oddalone o 9,5 s na tym SHA wykazały zmianę podstanu `(0) Ref:3`→`(9) Ref:3`, przy stałej czynności `ZS_READ_BOOKSTAND` i 15 zarejestrowanych callbackach percepcji w obu odczytach. To potwierdza zmianę obserwowanego stanu w tej rutynie, nie pełną historię AI ani percepcję celów.
- Rzeczywisty runtime I/H: fallback strafingu przesunął postać 212.278 w lewo i 212.021 w prawo; kierunki potwierdzone, orientacja odtworzona i wejście zwolnione. Watcher zaobserwował 6 próbek procesu, 6/6 skorelowanych pingów i `exit_observed`. Sterowanie boczne jest fallbackiem kierunku/chodu, a nie potwierdzeniem natywnych wejść `GAME_STRAFELEFT/RIGHT`.
- Automatycznie na aktualnym źródle: routing 79/79 nazw komend, mock 8/8 grup, walidacja sekwencji testowych oraz helpera trasy PASS; nie oznacza to semantycznego wykonania wszystkich komend w silniku. Test sekwencji timeoutu kontrolera na 6DAC przeszedł 5/5, ze zwolnieniem wejścia, post-checkiem i kolejnym pingiem. Osobny runtime zgodności v0.3.0 na 6DAC przeszedł 7/7 kontroli: `ping`, `vob`, `raycast`, `raycast_batch`, `surface_grid`, `camera_get` i `camera_restore`.
- Nie wykonano porównywalnego benchmarku tej DLL. Lokalny ZIP zawiera starszą DLL i nie jest zweryfikowaną paczką dla `57170021`. Kandydat nie został opublikowany.

## Wyniki historyczne — build 72DABD

- Historyczna DLL x86, build 72DABD: SHA-256 `72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303`.

Na historycznej DLL 72DABD, SHA-256 72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303, izolowany runtime kontrolera pokonał YGOBBO_GREEN: cztery potwierdzone zdarzenia OnDamage po 5 HP obniżyły cel z 20 do 0 HP. Zarejestrowano 5 prób ataku, reason:target_dead, 5662 ms, bohater 40/40 HP, input_released:true i działający kolejny ping. W tym przebiegu nie było próby bloku. Bufor zdarzeń odczytał ID 1–22 przy pojemności 512, dropped_total:0 i overflow:false.
Osobny test guarda na wcześniejszej DLL 75065B363D216C4F2DBF628E4E42A69C35FD91D2821D037D3AF5F83D39EEC792 rozpoczął się z bliskiej odległości: 47 impulsów GAME_PARADE, 47 wiadomości EV_PARADE, 382 klatki ataku przy obronie i 276 w zasięgu guarda; gracz pozostał przy 40/40 HP. Nie zarejestrowano ciosu rozstrzygniętego podczas obrony, więc jest to dowód nakładania się stanów, nie potwierdzenie redukcji obrażeń. Na 72DABD wykonano odrębny test z bliskiego startu: 0 prób ataku, 2 próby bloku, po 12 impulsów GAME_PARADE i wiadomości EV_PARADE, 185 klatek ataku przy obronie i 143 w zasięgu. W drugiej próbie move 13 wystąpił przy dystansie 135.3 i player_defending:true; HP gracza pozostało 40/40, ale nie zarejestrowano ciosu ani zmiany HP, a kontroler zakończył się no_progress po 12058 ms. Input zwolniono i kolejny ping działał. Efekt bloku nadal nie jest rozstrzygnięty.
- Ostatni test mock przed zmianą hooka obserwującego klatki AI zaliczył routing wszystkich 79 nazw oraz wybrane kontrole payloadów, typów JSON, potwierdzenia slota, deadline’u i anulowania. Po zmianie hooka nie powtórzono mocka. Testy zgodności wstecznej, blokady klienta, walidacji runnera, watchera i porównania snapshotów przeszły we wcześniejszych przebiegach. Siedmiostopniowa read-only sekwencja `diagnostic-smoke.json` przeszła w uruchomionym Gothicu.
- Nie jest to semantyczne wykonanie wszystkich 79 komend w silniku. Diagnostyczna sekwencja sprawdziła m.in. `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search` i `trade_state`.
- Wcześniejszy test `combat_engage` na Sheep (`target_vob_id` `w2-v11`) zakończył się `no_progress`, wykonał 0 prób ataku i nie zadał obrażeń; gracz bez wyposażonej broni zachował 40/40 HP. Na buildzie 46A467, w izolowanym Gothicu (NEWWORLD, własny slot 10, sztylet wyposażony i dobyty), `combat_engage` pokonał `YGOBBO_GREEN` w 3 602 ms: trzy trafienia `oCNpc::OnDamage` obniżyły HP celu 20→15→10→0; wynik `completed`, `reason=target_dead`, `dead:true`, `input_released:true`, gracz 40→40 HP i zero otrzymanych obrażeń. Drugi przebieg na tym samym buildzie zatrzymał się bez pokonania celu przy `minimum_player_health_reached` (cel 20→5, gracz 40→25, 15 prób ataku, 3 trafienia, wejście zwolnione); po zakończeniu kontrolera Goblin zadał jeszcze 5 HP. Pięć obserwacji stanu obrony nie pokryło się z rozstrzygnięciem żadnego trafienia jako `victim_defending_at_resolution:true`; udany przebieg nie podjął bloku.
- Na wcześniejszym buildzie 1108FAC1 `combat_engage` zgłosił `waiting_for_player_recovery` w 3 z 20 odczytów, po czym wznowił ataki i pokonał cel po 10 198 ms: 4 trafienia po 5 HP w 6 próbach, `reason=target_dead`, 118 klatek AI, gracz 40/40 HP i `input_released:true`.
- Wcześniejszy test route helpera na buildzie 019F6C38 zaplanował trzy waypointy. Podejście do startowego punktu zakończyło się `movement_stalled` po 3,832 ms i 279 klatkach AI; gracz przemieścił się o 1 308,903 jednostki, pozostał 824,239 jednostki od celu, a `input_released:true`. Późniejszy odczyt wykazał śmierć gracza (0/40 HP) po ataku `YGOBBO_GREEN`. Nie powtarzano testu w tym niebezpiecznym obszarze.
- Na wcześniejszej DLL 50550C81 `combat_engage` pokonał cel po 6 991 ms: 4 trafienia w 4 próbach, 100 klatek AI, HP 20→0; gracz zakończył z 40/40 HP, bez obrażeń, a wejście zwolniono. `waiting_for_player_recovery` pojawił się w 1/15 próbek. Historyczny build D3941B21 przetworzył bezpośrednie `combat_block` jako `GAME_PARADE`, lecz nie zaobserwował stanu obrony; późniejszy cios trafił przy `victim_defending_at_resolution:false`. Na wcześniejszej DLL 5AD6FBB1 kontroler zadał Goblinowi 5 HP (20→15), wysłał 25 `EV_PARADE` i zaobserwował `isDefending` przez 160 klatek; przeciwnik nie trafił w oknie guarda. Historyczna DLL 57514702 wykryła PREHIT: przy 160,979 jednostki gracz był poza limitem guarda 160, a 126 ms później, przy 148,414, hook `before_engine_ai` wysłał 11 `EV_PARADE`; `isDefending/PARADE` trwał 177 klatek, bez ciosu rozstrzygniętego podczas guarda. Kontroler wykonał 1 próbę, 0 trafień, Goblin 20/20 HP, gracz 40/40 HP; po 4 648 ms zakończył się z `max_attack_attempts`, `input_released:true`, a późniejszy `ping` zadziałał. Build 57514702 potwierdza wczesne wykrycie, wysłanie i stan obrony, ale nie redukcję obrażeń ani pokonanie celu. Uniknięcie konkretnego ataku pozostaje niepotwierdzone. Wyposażenie, handel, zamki, triggery oraz przepełnienie bufora nie zostały wtedy powtórzone; nie wykonano porównywalnego benchmarku. Wcześniejsze buildy mają częściowe potwierdzenia wyposażenia i handlu. Sprzedaż można cofnąć tylko wtedy, gdy gracz ma dość złota na transfer odwrotny. Wytrych nie ma komendy wykonawczej, a bezpośrednia aktywacja triggera nie jest zaimplementowana.
- W najnowszym przebiegu walki wszystkie 66 plików zapisów izolowanego testbedu zachowały SHA-256; nie utworzono, nie nadpisano ani nie usunięto żadnego zapisu. Testbed wrócił do bazowej DLL i konfiguracji, bez aktywnego procesu.

## Znane ograniczenia

- Kontroler walki jest ograniczoną maszyną stanów, nie autonomicznym graczem. Nie tworzy ani nie wybiera broni, nie wykonuje pathfindingu, nie stosuje automatycznego uniku i może zakończyć się bez próby ataku.
- `trade_state` raportuje stan aktywnego widoku handlu; osobne komendy odczytują wiersze, etapują transfer, zatwierdzają go lub próbują wycofać. Wycofanie wymaga możliwego transferu odwrotnego. `lock_state` nie ujawnia sekwencji wytrycha ani nie wykonuje otwierania; `mob_inspect` jest diagnostyczne.
- `trigger_search` i `trigger_inspect` są pasywne. Historia aktywacji i dynamiczne powiązania skryptowe są niedostępne.
- Zdarzenia `oCNpc::OnDamage` potwierdzają utratę HP, ale inne kategorie są próbkowane lub opisują wysłane żądanie; brak zdarzenia nie dowodzi braku działania.
- Route helper dziedziczy ograniczenia `player_walk_to`: nie omija przeszkód ani zagrożeń, a grafowa trasa nie dowodzi fizycznej przechodniości. Historyczna próba na buildzie `019F6C38` zakończyła się śmiercią gracza; zdrowa trasa 4/4 na `57170021` nie testowała śmierci, utknięcia ani przeszkód.
- Dla finalnej DLL wykonano dwie powtórki kontroli bez pluginu, fazy odczytów/eventów i pomiar zasobów podczas aktywnego kontrolera; brak pomiaru FPS/czasu klatki, a pomiar walki nie ma równoległej kontroli bez pluginu. Krótkie wartości CPU są zaszumione, a czasy klienta obejmują protokół plikowy.

## Pliki wydania

- [Pobierz paczkę Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.0/ZenGinDevBridge-0.4.0-win32.zip).
- [Pobierz sumy SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.0/SHA256SUMS-v0.4.0.txt) lub [otwórz stronę wydania](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.4.0).
- [Backlog dalszego rozwoju](docs/ROADMAP.md).
- To wydanie nie zostało wdrożone do GO3 ani GO3 DEV.

---

<a id="english-v040"></a>
# ZenGin DevBridge v0.4.0

**Public release · Windows x86 · protocol 1 · 79 API commands**

## Scope

- Retained all 57 v0.3.0 commands and added 22: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search`, and `trigger_inspect`.
- Added a bounded local test-sequence runner and four generic fixtures. Mutating sequences require `-AllowMutations`; their steps cannot be automatically retried; assertions and conditions distinguish a tested-feature failure from a transport problem.
- Added `Invoke-DevBridgeRoute.ps1`, which combines a WayNet route with successive `player_walk_to` attempts, and passive `Watch-DevBridgeSession.ps1` monitoring for a selected process and plugin marker.
- The event buffer now reports the `oCNpc::OnDamage` hook, combat input attempts/results, and sampled inventory and equipment changes. Capacity is 32–2048 entries, default 256.
- New state-changing operations are gated by the disabled-by-default `allow_combat_control` or existing `allow_world_interactions` setting.

## Release verification — 897E0102

- Current x86 Release DLL `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`; build exited 0. The API remains at 79 commands, protocol 1. Protocol mocks route all 79 names but do not prove semantic execution of every command.
- In isolated Gothic, the combat controller defeated `YGOBBO_GREEN`: target HP 20→0, four confirmed damage events, five attempts, player HP 40/40 and `input_released:true`. Controller cancellation passed 6/6 before attacking; a separate 5-second timeout ended as `timed_out` and released control. Parrying and dodging remain experimental.
- Trade on this DLL: Orlan buy/sell sequence passed 23/23 with both transactions committed. A separate test confirmed `trade_cancel`, arrow-purchase rollback, restored gold, and `trade.transfer_rollback` with `confirmed:true`. A further transfer without reopening the closed view was rejected; this is not evidence that trade remains active after cancel. Equipment passed 7/7 (15,894 ms); drop/pickup passed 5/5 (18,296 ms, found as `w2-v2`, inventory 1→0→1).
- Route to the touchplate passed all 23/23 segments, 9,430.636 units, 78,214 ms; no teleportation was used, and every segment reported `target_reached` and `input_released:true`. A separate healthy route passed 4/4. Interaction with `w2-v19` activated mover `EVT_XARDAS_SECRET_01` from `closed` to `open`, keyframe 0→1; mob/mover callbacks were recorded. An auxiliary attempt with an 8-second budget ended with `movement_timeout` on the last segment and released input. That budget was too short for this path and is not evidence of a completed segment.
- Lateral fallback on the same exact DLL moved the player left 129.107 units (signed lateral projection −128.916) and right 127.883 (+127.693), with 250 ms per direction. `lateral_heading_forward` returned restored orientation, released input, a matching world and 40/40 HP in both directions; the follow-up ping passed. Native `GAME_STRAFELEFT/RIGHT` input remains unconfirmed.
- Five Xardas samples produced four filterable substate-transition events; action and routine stayed constant, so this is not full dynamic-AI diagnostics. Event filtering returned the expected records; the 32-entry ring reported `overflow:true`, `dropped_total:54`. Two watcher runtimes on this DLL confirmed API probes, process exit and loading: the slot-10 load session had 23 rows (14 running, 8 loading/transition, 1 exit); one ping probe timed out after 6,264 ms, then the API responded again and `save_status` confirmed loading after 20,024 ms. A timeout during loading does not confirm a game hang. No external live-log source was supplied, and CodeMaster/other trigger families were not activated.
- Route-helper validation passed 8/8; watcher and sequence-runner mocks passed. Runtime `-CancelFile` passed on a read-only sequence, and a separate ping passed after cancellation. Death/stuck/unconscious route cases are fixtures, not failures induced in Gothic.
- Idle benchmark against the no-plugin control: two fresh runs per configuration, with the same 15-second warmup and 15-second sample. Average Gothic CPU was 3.23% without the plugin and 2.78% with DLL 897E0102 (−0.44 pp; this short sample should not be read as a load reduction). Average private memory was about 207.7 MiB without the plugin and 213.0 MiB with the plugin (+5.3 MiB). FPS and frame time were unavailable.
- Read/event phase on the same DLL: 45 read-only calls and 45 with event recording, 90/90 successful; median client call 1,188/1,174 ms, p95 3,879–5,946 ms, throughput 0.51–0.63/s. Timings include launching the PowerShell client and file protocol, not only the plugin. Game CPU was 2.08%/1.84%; capacity-256 buffer had one event and no drops.
- Active-controller phase on the exact DLL: actual `combat_engage` defeated `YGOBBO_GREEN` (20→0 HP, four confirmed hits, seven attempts, hero HP 40/40, control released), with 23 `combat_status` reads. The 33.096-second window used 8.71% of logical processors; working set was 463.4–471.1 MiB; private memory 465.5–475.2 MiB; 39 threads and up to 44,942 handles. This is one measurement in a loaded game world, with no no-plugin fight control.
- Benchmark cleanup restored the current-save copies from owned slot 10 after their matching pre-test SHA-256 values were confirmed; all 66 files retained the expected hashes. Baseline DLL/config/System DLL were restored and the owned process closed.
- Runtime and performance results apply only to this DLL. The final release package has 43 entries, its manifest validates every file hash, and this exact archive was installed in isolated Gothic: the packaged DLL hash matched, all 10 packaged PowerShell scripts and 10 sequence JSON files parsed, the diagnostic sequence passed `-ValidateOnly`, and the game returned `ping`, `MENU_MAIN`, and a follow-up `ping` with mutating permissions disabled. The package was published as v0.4.0; it was not deployed to GO3 or GO3 DEV.

## Historical verification details from earlier builds

The following entries preserve pre-publication checkpoint status. References to local or unpublished candidates apply only to those historical builds.

- Previous local x86 Release candidate: build `57170021`, SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. The following results remain assigned to their stated builds, not to the current `897E0102` DLL.
- On the same exact DLL, equipment-change.pl.json passed 7/7 in 15,371 ms, confirming equip/draw/sheath/unequip and the final state. The local drop/pickup sequence passed 5/5 in 12,997 ms: one dagger was dropped (inventory 1→0), found as VOb w2-v2 at distance 107.300, then picked up (0→1), as confirmed by inventory reads. Search returned the expected item but was truncated after 22,144 of 23,695 nodes; it does not prove a complete world scan. All 60 save hashes were retained and no save was issued. The DLL and API command count did not change.
- On this exact DLL, Orlan's actual trade sequence passed 23/23 steps in 58,547 ms. The dagger sale was committed (inventory 1→0, gold 0→1), then one arrow was purchased (NPC stock 21→20, inventory 0→1, gold 1→0); `trade.transaction_confirmed`, a final read showing one arrow, and a follow-up ping confirmed the result. Owned slot 10 and all 60 existing saves remained unchanged. `oCNpc::BeamTo` (18,512.807 units) was used only to position the test setup near Orlan; the conversation and transactions followed the normal game path. This does not prove trade behavior for every merchant configuration.
- On exact DLL `57170021`, a real Gothic route `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01` completed all 4/4 segments. After the client change, it ran without overriding `DurationMs`: 3,583.468 units of movement, 38,059 ms, final segment 10,940 ms, HP 40/40, all input released. An earlier attempt with 8,000 ms on the same route stopped on the final segment with `movement_timeout`, 514.589 units from the target; at 15,000 ms the first controlled run's final segment took 11,022 ms. Automated route-helper validation passed 7/7. Event filtering, capacity-32 overflow (7 dropped, 32 retained), search for 130 triggers/2 movers, Xardas inspection, and passive trigger/mover inspections worked. No trigger/mover activation or AI transition was confirmed. This is the current-build evidence; trade, CodeMaster, and other runtime results below are explicitly attributed to earlier builds `8D79A7F7` or `6DAC53FE`.
- On the earlier build `8D79A7F7`, passive CodeMaster inspection in Gothic returned three configured switches with resolved VOb references, activation count 0, a correct event filter, and overflow of 7 records at capacity 32. No trigger or mover was activated. Orlan's trade sequence on that SHA passed 23/23 in 55,243 ms: the dagger sale changed inventory 1→0 and gold 0→1; the arrow purchase changed NPC stock 21→20, inventory 0→1, and gold 1→0; a transaction event and follow-up ping confirmed the result. The other runtime results below are for build `6DAC53FE` and are not attributed to the current SHA.
- Actual B/F runtime on test slot 10: the Orlan sequence passed 23/23 (69,111 ms); dagger sale committed (inventory 1→0, gold 0→1), arrow purchase committed (NPC stock 21→20, player 0→1, gold 1→0). `dialogue_advance` processed one AI frame, released input, and confirmed a text change. Separate runs on this DLL confirmed `item_drop`/`item_pickup` 1→0→1 and the 7/7 equip/draw/sheath/unequip cycle. No game save was changed.
- Actual E runtime: an 18/18 WayNet route reached the touchplate, normal `GAME_ACTION` interaction confirmed switch state 0/0→1/1, and its linked mover completed `closed`→`open`, keyframe 0→1. One `world.mover_callback` was recorded; `world.trigger_callback` did not occur in this scenario, and CodeMaster hooks are not considered runtime-confirmed.
- Actual G runtime: one multi-segment request reached 4/4 targets, with a player-state check after every segment; total movement was 3,478.447 units, without teleportation, damage, or combat. Route death-detection helper validation passed 3/3 (simulated death branches plus a healthy case).
- Actual D/C runtime: exact-type filtering and a capacity-32 event buffer were confirmed; after overflow, 32 entries remained, `dropped_total:44`, `overflow:true`. Two Xardas reads 9.5 s apart on this SHA showed a substate change from `(0) Ref:3` to `(9) Ref:3`, while action `ZS_READ_BOOKSTAND` remained constant and all 15 registered perception callbacks remained present. This confirms an observed state change within that routine, not a full AI history or target-perception history.
- Actual I/H runtime: fallback strafing moved the player 212.278 units left and 212.021 right; direction was correct, orientation restored, and input released. The watcher recorded 6 process samples, 6/6 correlated pings, and `exit_observed`. Lateral motion uses a heading/walk fallback; this does not confirm native `GAME_STRAFELEFT/RIGHT` input.
- Automated checks on current source: routing of 79/79 command names, mock 8/8 groups, sequence-runner validation, and route-helper validation passed; these do not constitute semantic execution of all commands in the engine. A controller-timeout sequence on 6DAC passed 5/5, with input release, a post-check, and a follow-up ping. A separate v0.3.0 runtime compatibility regression on 6DAC passed 7/7 checks: `ping`, `vob`, `raycast`, `raycast_batch`, `surface_grid`, `camera_get`, and `camera_restore`.
- No comparable benchmark was taken for this DLL. The existing local ZIP contains an older DLL and is not a verified package for `57170021`. The candidate is unpublished.

## Historical results — build 72DABD

- Historical local Windows x86 DLL build 72DABD: SHA-256 `72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303`.

On historical DLL 72DABD, SHA-256 72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303, isolated controller runtime defeated YGOBBO_GREEN: four confirmed OnDamage events of 5 HP reduced the target from 20 to 0 HP. The run recorded 5 attack attempts, reason:target_dead, 5,662 ms, player health 40/40, input_released:true, and a working follow-up ping. This run made no block attempt. The event buffer returned IDs 1–22 at capacity 512, dropped_total:0, overflow:false.
A separate guard test on earlier DLL 75065B363D216C4F2DBF628E4E42A69C35FD91D2821D037D3AF5F83D39EEC792 started at close range: it submitted 47 GAME_PARADE pulses and 47 EV_PARADE messages, observed 382 target attack frames while defending and 276 within guard range, and the player stayed at 40/40 HP. No hit was recorded as resolving during defense, so this shows state overlap but does not confirm damage reduction. A separate close-start guard test was run on 72DABD: 0 attack attempts, 2 block attempts, 12 GAME_PARADE pulses and 12 EV_PARADE messages, with 185 target attack frames while defending and 143 within guard range. During the second attempt, move 13 occurred at distance 135.3 with player_defending:true; player HP remained 40/40, but no hit or HP change was recorded, and the controller ended as no_progress after 12,058 ms. Input was released and the next ping succeeded. The block effect remains unresolved.
- The last mock before the AI-frame observation hook changed passed routing for all 79 names and selected checks for payloads, JSON types, slot confirmation, deadlines, and cancellation. The mock has not been rerun since that hook change. Backward-compatibility, client-lock, runner-validation, watcher, and snapshot-comparison tests passed in earlier runs. The seven-step read-only `diagnostic-smoke.json` sequence passed in running Gothic.
- This is not semantic execution of all 79 commands in the engine. The diagnostic sequence checked `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search`, and `trade_state`, among other response assertions.
- An earlier `combat_engage` test against Sheep (`target_vob_id` `w2-v11`) ended with `no_progress`, made 0 attack attempts, and dealt no damage; the player had no equipped weapon and remained at 40/40 HP. On build 46A467 in isolated Gothic (NEWWORLD, owned slot 10, dagger equipped and drawn), `combat_engage` defeated `YGOBBO_GREEN` in 3,602 ms: three `oCNpc::OnDamage` hits lowered target HP 20→15→10→0; result `completed`, `reason=target_dead`, `dead:true`, `input_released:true`, player 40→40 HP and no damage received. A second run on the same build stopped before defeating the target with `minimum_player_health_reached` (target 20→5, player 40→25, 15 attack attempts, 3 hits, input released); the Goblin dealt a further 5 HP after the controller finished. Five observations of defending state did not coincide with any hit resolving as `victim_defending_at_resolution:true`; the successful run did not attempt a block.
- On the earlier build 1108FAC1, `combat_engage` reported `waiting_for_player_recovery` in 3 of 20 status reads, then resumed and defeated the target after 10,198 ms: four 5 HP hits in six attempts; `reason=target_dead`, 118 AI frames, player at 40/40 HP, and `input_released:true`.
- An earlier route-helper test on build 019F6C38 planned three waypoints. The approach to the start waypoint ended with `movement_stalled` after 3,832 ms and 279 AI frames; the player moved 1,308.903 units, remained 824.239 units from the target, and reported `input_released:true`. A later read showed the player dead (0/40 HP) after an attack by `YGOBBO_GREEN`. The test was not repeated in this dangerous area.
- On earlier DLL 50550C81, `combat_engage` defeated the target after 6,991 ms: four hits in four attempts, 100 AI frames, HP 20→0; the player ended at 40/40 HP, took no damage, and input was released. `waiting_for_player_recovery` appeared in 1/15 samples. Historical build D3941B21 processed direct `combat_block` as `GAME_PARADE` but did not observe a defending state; a later hit resolved with `victim_defending_at_resolution:false`. On earlier DLL 5AD6FBB1, the controller dealt 5 HP to the Goblin (20→15), submitted 25 `EV_PARADE` messages, and observed `isDefending` for 160 frames; the opponent did not hit during that guard. Historical DLL 57514702 detected PREHIT: at 160.979 units the player was outside the 160-unit guard limit; 126 ms later, at 148.414, the `before_engine_ai` hook sent 11 `EV_PARADE` messages; `isDefending/PARADE` lasted 177 frames with no hit resolving during the guard. The controller made 1 attempt and landed 0 hits; Goblin remained at 20/20 HP, player at 40/40 HP. It ended after 4,648 ms with `max_attack_attempts` and `input_released:true`; a later `ping` succeeded. That build confirms early detection, submission, and a defending state, but not damage reduction or defeat. Avoiding a specific attack remains unconfirmed. Equipment, trade, locks, triggers, and buffer overflow have not been retested on that build; no comparable benchmark was taken. Earlier builds provide partial runtime confirmation for equipment and trade. Sale rollback requires enough player gold for the reverse transfer. There is no lockpick action; direct trigger activation is not implemented.
- In the latest combat run, all 66 isolated testbed save files retained their SHA-256 values; none was created, overwritten, or deleted. The testbed was restored to its baseline DLL and configuration, with no active process.

## Known limitations

- The combat controller is a bounded state machine, not an autonomous player. It does not create or select weapons, pathfind, automatically dodge, and may finish without an attack attempt.
- `trade_state` reports the active trade view; dedicated commands list rows, stage a transfer, commit it, or attempt to roll it back. Rollback requires the reverse transfer to be possible. `lock_state` does not reveal the lockpick sequence or open the lock. `mob_inspect` is diagnostic.
- `trigger_search` and `trigger_inspect` are passive. Activation history and dynamic script links are unavailable.
- `oCNpc::OnDamage` events confirm HP loss, while other categories are sampled or describe a submitted request; absence of an event does not prove that nothing happened.
- The route helper inherits `player_walk_to` limitations: it does not avoid obstacles or threats, and a graph route does not prove physical traversability. A historical attempt on build `019F6C38` ended with the player dying; the healthy 4/4 route on `57170021` did not test death, stuck movement, or obstacles.
- The final DLL was measured in two no-plugin/plugged idle repetitions, read/event phases, and one active-controller run. FPS/frame time were unavailable, and the active fight has no no-plugin control. Short CPU values are noisy; client latency includes the file protocol.

## Release files

- [Download the Windows x86 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.0/ZenGinDevBridge-0.4.0-win32.zip).
- [Download the SHA-256 checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.0/SHA256SUMS-v0.4.0.txt) or [open the release page](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.4.0).
- [Follow-up backlog](docs/ROADMAP.en.md).
- This release has not been deployed to GO3 or GO3 DEV.

---

<a id="polski"></a>
# ZenGin DevBridge v0.3.0

**Pre-release · Windows x86 · protokół 1**

## Zmiany

- API rozszerzono z 31 do 57 komend, zachowując istniejące formaty żądań i protokół 1.
- Nowe obszary obejmują stan gry i menu, bezpieczny odczyt i obsługę zapisów, dialogi i ich historię, interakcje ze światem i ekwipunkiem oraz ograniczony bufor zdarzeń runtime.
- Operacje zmieniające stan wymagają osobnych uprawnień, domyślnie wyłączonych. Wczytywanie i nadpisywanie zapisów wymagają potwierdzenia slotu.
- Paczka zawiera 29 wymaganych plików: DLL, klienta PowerShell, dokumentację PL/EN, skrypty użytkowe i wszystkie noty licencyjne. Gra, testbed i zapisy testowe nie są dołączone.

## Weryfikacja

- SHA-256 zweryfikowanej DLL: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. Nie przebudowywano jej przy przygotowaniu wydania.
- DLL została uruchomiona w izolowanym Gothic II 2.6 (fix) z Union 1.0M. Klient z paczki potwierdził komunikację i `ping` zgłaszający wersję `0.3.0` oraz protokół `1`; sprawdzono menu, operacje na własnych zapisach testowych, rozmowę z Xardasem i odzyskanie sterowania po dialogu.
- Interakcja z łóżkiem wykorzystała zwykłe wejście `GAME_ACTION` przez hook AI gracza. Diagnostyka potwierdziła zmianę stanu ciała i powiązanie z obiektem; menu wyboru snu jest obecnie klasyfikowane jako widok związany z `PC_HERO`.
- Automatyczny test klienta i mock routingu zaliczył wszystkie 57 nazw komend, pola payloadu, typy JSON, potwierdzenie slotu, deadline, anulowanie i kolejny `ping`. To nie jest semantyczne wykonanie wszystkich 57 komend w silniku. Siedem kontroli zgodności klienta i test współbieżności blokady również przeszły.
- Trasę ruchu złożoną z 22 odcinków WayNetu przetestowano na wcześniejszej DLL 0A74; nie powtarzano jej na finalnej DLL. Dla finalnej kompilacji nie wykonano benchmarku.

## Ograniczenia

- Sterowanie boczne pozostaje eksperymentalne. `player_walk_to` nie omija przeszkód; wynik wyznaczenia trasy lub zakończenia żądania sam w sobie nie potwierdza przechodniości.
- Rozpoznawanie dialogów nie odróżnia jeszcze poprawnie widoku wyboru snu od widoku dialogu NPC.
- Obsługa zdarzeń jest częściowa: bufor raportuje obserwowane zmiany świata, gracza, pauzy, menu, dialogu i operacji zapisu/odczytu oraz próby interakcji. Nie śledzi niezawodnie wszystkich śmierci i obrażeń NPC, triggerów, zmian moverów ani dziennika.
- Skanowanie ma ograniczone budżety czasu, inspekcja moverów jest pasywna, a niepusta hierarchia VObów nie została potwierdzona w testowanej scenie.
- Wcześniejsze pomiary wydajności dotyczą starszych DLL i nie opisują v0.3.0.

## Pliki wydania

- [Pobierz paczkę Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip)
- [Sumy kontrolne SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt)
- [Strona wydania v0.3.0](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0)

<a id="english"></a>
# ZenGin DevBridge v0.3.0

**Pre-release · Windows x86 · protocol 1**

## Changes

- The API grew from 31 to 57 commands while preserving existing request formats and protocol 1.
- New areas include game state and menus, safe save inspection and operations, dialogue and its history, world and inventory interactions, and a bounded runtime event buffer.
- State-changing operations require separate permissions, disabled by default. Loading and overwriting saves require slot confirmation.
- The package contains all 29 required files: the DLL, PowerShell client, PL/EN documentation, utility scripts, and all license notices. The game, testbed, and test saves are not included.

## Verification

- SHA-256 of the verified DLL: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. It was not rebuilt for release preparation.
- The DLL ran in isolated Gothic II 2.6 (fix) with Union 1.0M. The bundled client confirmed communication and `ping` reporting version `0.3.0` and protocol `1`; checks covered menus, operations on test-owned saves, a conversation with Xardas, and control restoration after dialogue.
- The bed interaction used ordinary `GAME_ACTION` input through the player AI hook. Diagnostics confirmed a body-state change and binding to the object; the sleep-choice menu is currently classified as a view associated with `PC_HERO`.
- The automated client and mock-routing test passed all 57 command names, payload fields, JSON types, slot confirmation, deadline, cancellation, and a subsequent `ping`. This is not semantic execution of all 57 commands in the engine. Seven client compatibility checks and the client-lock concurrency test also passed.
- A 22-segment WayNet route was tested on earlier DLL 0A74; it was not repeated on the final DLL. No benchmark was taken for the final build.

## Limitations

- Lateral control remains experimental. `player_walk_to` does not avoid obstacles; a computed route or completed request alone does not confirm traversability.
- Dialogue detection does not yet reliably distinguish the sleep-choice view from an NPC dialogue view.
- Event support is partial: the buffer reports observed world, player, pause, menu, dialogue, save/load changes, and interaction attempts. It does not reliably track all NPC deaths and damage, triggers, mover changes, or journal changes.
- Scans have bounded time budgets, mover inspection is passive, and non-empty VOb hierarchies were not confirmed in the tested scene.
- Earlier performance samples describe older DLLs and do not characterize v0.3.0.

## Release files

- [Download the Windows x86 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip)
- [SHA-256 checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt)
- [v0.3.0 release page](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0)
