[🇵🇱 Polski](ROADMAP.md) | [🇬🇧 English](ROADMAP.en.md)

## v1.1.0 — wydanie stabilne

[Pobierz Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/ZenGinDevBridge-1.1.0-win32.zip) · [Sumy SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/SHA256SUMS-v1.1.0.txt)

[Audyt kompletności](../../V1.1.0-FUNCTIONAL-AUDIT.md) porównuje mechaniki gry z możliwościami v1.0.0.
[Macierz](../../V1.1.0-FEATURE-MATRIX.md) podaje stan każdej z nich, a [plan](../v1.1.0/V1.1.0-IMPLEMENTATION-PLAN.md) proponowany zakres.
Zatwierdzony zakres P1 i P2 jest wykonany; wyniki podaje [raport](../../V1.1.0-IMPLEMENTATION-REPORT.md).
Właściciel zaakceptował odnotowane odstępstwa i ograniczenia. Pozycje P3 i P4 z planu, w tym zmiana ustawień i pomijanie filmów, pozostają poza tym wydaniem.

## Stabilizacja v1.0.0 — wydanie stabilne

Pierwsze pełne stabilne wydanie jest opublikowane. [Walidacja](../v1.0.0/V1.0.0-VALIDATION.md) podaje
wyniki i przyjęte odstępstwa, a [niezależny audyt](../v1.0.0/V1.0.0-FINAL-AUDIT.md) koryguje ich interpretację.

## Walka autonomiczna v0.9.5 — wydanie stabilne

Kontroler hybrydowy walczy bronią białą, pięściami, łukiem, kuszą i czarami.
[Walidacja](../v0.9.5/V0.9.5-COMBAT-VALIDATION.md) podaje wyniki i ograniczenia. Możliwe dalsze
kierunki to walka z trzema i więcej silnymi bestiami, utrzymywanie dystansu przez maga,
inne czary oraz przeciwnicy walczący na odległość.

## Nawigacja v0.9.0 — wydanie stabilne

Wydanie zawiera nawigację hybrydową z lokalnym omijaniem NPC. [Badania](../v0.9.0/V0.9.0-NAVIGATION-RESEARCH.md)
opisują wybór rozwiązania i ograniczenia. [Walidacja](../v0.9.0/V0.9.0-NAVIGATION-VALIDATION.md)
podaje wyniki i pozostałe ograniczenia. Możliwe dalsze kierunki to szybszy wybór
objazdu przy ciasnym starcie, pewniejsze wspinanie, drabiny i NavMesh.

Mikstury, handel i przyrost liczby uchwytów po wczytaniu świata wyjaśniono w v1.0.0.
Do zbadania pozostaje dokładniejszy pomiar wpływu na płynność.

# Backlog i dalsze badania

## Dostęp do API v0.8.5 — wydanie stabilne

Katalog, schematy, kontrolę kontraktów i diagnostykę klienta opisuje [przewodnik](../../API-ACCESSIBILITY.md). [Walidacja](../v0.8.5/V0.8.5-EXTENDED-VALIDATION.md) dokumentuje 118 otwartych wystąpień pól i niepotwierdzone warianty. Adapter MCP pozostaje opcjonalnym kierunkiem dla klientów bez dostępu do terminala. Dalszy zakres wersji nie został ustalony.

## Automatyzacja v0.8.0 — wydanie stabilne

Porównania, agregacja, checkpointy i replay rozwijają istniejący runner. Zakres i ograniczenia opisuje [przewodnik](../../ADVANCED-TESTING.md). Pełniejsze odciski stanu świata i odtwarzanie niedeterministycznych zdarzeń pozostają możliwymi kierunkami badań.

## Diagnostyka obrazu i audio v0.7.0

Wydanie stabilne rozszerza inspekcję wizualną i dodaje odczyty zasobów oraz audio. [Przewodnik](../../VISUAL-AUDIO-DIAGNOSTICS.md) opisuje ograniczenia próbkowania, a [walidacja](../v0.7.0/V0.7.0-EXTENDED-VALIDATION.md) wyniki pomiarów i diagnostykę responsywności. Dalsze badania mogą objąć dokładniejsze rozpoznawanie krótkich zdarzeń i źródeł zasobów.

## Automatyczne testowanie v0.6.5 — wydanie stabilne

Zakres obejmuje sekwencje, zestawy, asercje i bezpieczne odtwarzanie zapisu. [Rozszerzona walidacja](../v0.6.5/V0.6.5-EXTENDED-VALIDATION.md) opisuje dowody, wykrywanie wczytania tego samego świata i ograniczenia. Dalsze badania mogą objąć dokładniejsze obserwacje krótkotrwałych zdarzeń i długotrwałe profilowanie pamięci.

## Diagnostyka v0.6.0 — wydanie stabilne

Integracja obejmuje śledzenie `DoStack`, obserwację zmiennych, NPC i dziennika, metadane dialogów oraz diagnostykę wizualną. [Macierz integracji](../v0.6.0/V0.6.0-DIAGNOSTICS-PLAN.md) i [przewodnik](../../SCRIPT-DIAGNOSTICS.md) opisują zakres. [Walidacja](../v0.6.0/V0.6.0-VALIDATION.md) zawiera wyniki z gry i pomiary. Walidacja CodeMaster potwierdziła łańcuch dwóch przełączników, listy triggerów i moverów. Dalsze badania mogą objąć krótkie stany między próbkami i głębsze łańcuchy zdarzeń.

## Nawigacja v0.5.5

Wydanie v0.5.5 obejmuje kontroler nawigacji. [Walidacja](../v0.5.5/V0.5.5-NAVIGATION-VALIDATION.md)
potwierdza odzyskanie po fizycznym postoju. Podejście do przełącznika
za przeszkodą miało ograniczoną powtarzalność. Dalsze badania obejmują
wąskie przejścia i dynamiczne przeszkody.

## Stan po v0.5.0

Wydanie obejmuje 80 komend i protokół 1. Rozszerzono ruch, mechaniki wyposażenia i interakcji oraz dodano sześć profili testowych. [Macierz](../v0.5.0/V0.5.0-TEST-COVERAGE.md) zawiera 157 PASS, 2 PARTIAL i 0 FAIL. Dalsze badania obejmują obserwację BS_CASTING, szersze porównanie zachowania API i pomiary wydajności w innych scenach. Obrona pozostaje eksperymentalna.

## Historyczny punkt odniesienia v0.4.0

Wydanie v0.4.0 zachowuje 79 komend API i protokół 1. Na dokładnej DLL `897E0102` zebrano osobne artefakty runtime dla 51 komend; routing mock sprawdził 79/79 nazw, lecz nie potwierdza działania każdej komendy w silniku. Potwierdzone scenariusze i ograniczenia opisuje [raport środowiska testowego](../testbed/TESTBED-STATUS.md), a szczegółowe zmiany i historyczne eksperymenty — [dziennik zmian](../../../CHANGELOG.md) oraz [informacje o wydaniu](../../../RELEASE-NOTES.md).

Ten backlog opisuje możliwe usprawnienia kolejnych wersji. Nie zmienia zakresu ani deklaracji wydania v0.4.0.

## Backlog

### Walka defensywna

- Skutecznie potwierdzić parowanie konkretnego ciosu, unik i bezpieczny kontratak w kontrolowanej scenie testowej.
- Zachować rozróżnienie między wysłaniem `GAME_PARADE`/`EV_PARADE`, chwilową obserwacją `CanParade` lub `isDefending` a faktycznym uniknięciem obrażeń.
- W dotychczasowych próbach trafienia często rozstrzygały się po zamknięciu okna guarda; przy obrażeniach `CanParade` i stan obrony bywały już fałszywe, a `combat.parry_effect` nie potwierdzał skutecznej mitigacji. Wydłużanie guarda, zmiana przerw i ograniczanie prób bloku nie dały jednoznacznego dowodu skutecznego parowania. Szczegóły wraz z SHA kompilacji są zachowane w changelogu i raportach testbedu.
- Nie traktować lepszego wyniku HP ani samego zakończenia walki jako dowodu działania obrony.

### Ruch boczny

- Zbadać natywne wejścia silnika `GAME_STRAFELEFT` i `GAME_STRAFERIGHT` w różnych stanach AI i konfiguracjach.
- Aktualny `lateral_heading_forward` ustawia chwilowo kierunek prostopadły, stosuje ruch do przodu i przywraca orientację; ten fallback fizycznie przesunął postać w obie strony. Natywne wejście boczne pozostaje niepotwierdzone. W starszych próbach samo wejście strafe nie zmieniało pozycji X/Z.

### Diagnostyka NPC i AI

- Poszerzyć bezpieczne, próbkowane obserwacje o zmiany celu, kolejki zadań, zachowania, percepcji, ruchu, dialogu i walki.
- Obecne przejścia `world.npc_state_transition` są wykrywane przy jawnych odczytach `npc_inspect`; mogą pominąć krótkie stany i nie stanowią ciągłej historii. Na v0.4.0 runtime potwierdził podstan czytania Xardasa przy niezmienionej akcji i rutynie.
- Dodać reprezentatywne obserwacje zmian dziennika i innych przejść AI bez nieograniczonego odpytywania co klatkę.

### Zdarzenia, triggery i obiekty

- Rozszerzyć pokrycie pochodzenia zdarzeń i przejść dziennika; zachować jawne filtrowanie, ograniczoną pojemność i licznik utraconych wpisów.
- Przetestować łańcuchy `zCCodeMaster`, callbacki CodeMastera i inne klasy triggerów w odizolowanym scenariuszu, potwierdzając skutek w świecie. Aktywacja touchplate’u `w2-v19` i movera `EVT_XARDAS_SECRET_01` jest potwierdzona; CodeMaster i inne rodziny nie.
- Dodać bezpieczne scenariusze interakcji z zamkniętymi obiektami, w tym pozytywny przypadek użycia klucza. `lock_state` pozostaje diagnostyczne; API nie wykonuje wytrycha.

### Nawigacja i obsługa błędów

- Rozszerzyć testy fizycznych tras o kontrolowane przeszkody, przerwanie przez walkę, utknięcie, śmierć i nieprzytomność oraz odzyskiwanie po błędzie.
- Obecna trasa WayNet opisuje graf; nie gwarantuje przechodniości. Helper nie omija przeszkód. Śmierć, nieprzytomność i utknięcie są pokryte fixture’ami, ale nie były wymuszane w runtime Gothica. Odpowiedź `player_dead`, HP równe zero lub zaobserwowana nieprzytomność nie mogą zaliczyć trasy jako ukończonej.

### Sekwencje, watcher i wydajność

- Dopracować niejednoznaczny wynik operacji mutującej, gdy API nie odpowie po sygnale anulowania; brak odpowiedzi nie rozstrzyga, czy silnik zdążył wykonać zmianę.
- Dodać źródło zewnętrznych logów do sesji watchera i określić zachowanie API w dłuższych przejściach ładowania. Na v0.4.0 watcher poprawnie sklasyfikował ładowanie; jedna sonda `ping` przekroczyła termin, po czym API wróciło.
- Rozszerzyć pomiary o FPS/czas klatki i porównywalną kontrolę bez pluginu podczas aktywnego kontrolera. Obecny benchmark obejmuje krótkie próbki CPU/pamięci oraz czasy lokalnego klienta wraz z protokołem plikowym.
- Uzupełniać macierz runtime dla pozostałych komend i wariantów silnika, nie utożsamiając routingu mock z potwierdzeniem w Gothicu.

## Zasady kontynuacji

- Zachować zgodność wsteczną protokołu 1, wszystkie dotychczasowe komendy i domyślnie wyłączone uprawnienia zmieniające stan.
- Utrzymywać osobne dowody dla konkretnego SHA DLL; nie przenosić wyniku starszej kompilacji na nowszą.
- Wykonywać testy w izolowanym testbedzie, zachowywać zapisy użytkownika i kończyć wyłącznie własne procesy testowe.
- Przed testami scenariuszy prywatnych stosować lokalne mapowania symboli i konfigurację, bez umieszczania prywatnej zawartości w publicznym repozytorium lub paczkach.
