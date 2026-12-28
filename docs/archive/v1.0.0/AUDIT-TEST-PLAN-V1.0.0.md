[🇵🇱 Polski](AUDIT-TEST-PLAN-V1.0.0.md) | [🇬🇧 English](AUDIT-TEST-PLAN-V1.0.0.en.md)

# Walidacja i regresja przed decyzją v1.0.0

To plan przyszłych testów, nie wyniki z tego audytu. Identyfikatory prowadzą do [rejestru](AUDIT-FINDINGS-V1.0.0.md). Przed pierwszą próbą zamrozić scenariusze, tolerancje, limity, zasady wykluczenia, kryteria i liczbę prób. Zmiany po starcie tworzą oddzielną serię.

## Warunki wspólne

Pracować wyłącznie w izolowanym środowisku z wystarczającym miejscem ponad próg skryptu. Sprawdzić sumy bazowego zapisu, DLL, konfiguracji i klienta, zapisać PID i ścieżkę własnego procesu lokalnie. Nie testować nadpisywania na zapisach użytkownika. Przywracać bazę po każdej mutacji, kontrolować operację, slot, generację, bohatera i ekwipunek. Po niepotwierdzonym wyniku zatrzymać mutacje. Po sesji sprawdzić sumy, ustawienia, klawisze, aktywne żądania i blokady. Zamknąć tylko własny proces.

Każdy wynik zapisuje rodzaj dowodu, rewizję, numer próby, warunki wejściowe, oczekiwanie, odpowiedź, niezależny skutek, czas, przyczynę końca i stan po sprzątaniu. PASS wymaga wszystkich asercji. FAIL oznacza sprzeczny skutek, ERROR awarię pomiaru, PARTIAL brak części dowodu, NOT RUN brak właściwych warunków. Nie zastępować pierwszej próby powtórką.

## T01 · A01 A11 A15 · IPC

Atrapa systemu plików i istniejące Invoke-ClientLockTests oraz Invoke-ClientRecoveryTests. Po 10 powtórzeń wariantu normalnego, spóźnienia 4,2 s, błędu odczytu przed publikacją i po niej, chwilowo zajętego pliku, trwałej niedostępności, awarii zapisu sygnału i zakończenia klienta. Rozróżnić błąd transportu i obcy ID. Licznik skutków najwyżej jeden na intencję, dokładnie jeden po uprzednim wykonaniu. Zero usunięć cudzego żądania. Po trwałym błędzie wynik jawnie niepotwierdzony. Po rozstrzygnięciu kolejny ping. Powtórzyć po jednej bezpiecznej próbie zwykłej i anulowanej w grze z odczytem stanu.

## T02 · A02 A12 · TestSuite

Atrapa IPC i drugi klient. Przerwać odzyskiwanie po odczycie, otwarciu menu, zgłoszeniu wczytania i przed sprawdzeniem odcisku. Powtórzyć z brakiem odpowiedzi, błędnym typem ok, niezgodną komendą i protokołem. Każdorazowo wymagać zachowania blokady do pełnego potwierdzenia lub jawnej decyzji operatora. Następnie wykonać poprawne odtworzenie i sprawdzić rozliczenie wyłącznie odpowiednich ID. Użyć Invoke-MultiSlotBaselineTests i sekwencji A → B → A → B w Gothic II, dwa różne odciski tego samego świata.

## T03 · A03 A13 · save_create / save_load

Test klienta i menedżera zapisu na atrapach, następnie tylko jednorazowe sloty w grze. Identyczne żądanie z tym samym ID zwraca ten sam wynik bez drugiego skutku. Inny rodzaj lub slot z tym ID wymaga jawnego konfliktu. Brak lub niezgodność potwierdzenia zajętego slotu, anulowanie i przekroczony termin pozostawiają nazwę i pliki bez zmian. Udane wczytanie potwierdzić jak T02.

## T04 · A04 A05 A19 · API

Uruchomić `node tools/check-api-contract.mjs --self-test` i `node tools/generate-api-schemas.mjs --check`. Dla każdej pozycji [macierzy](AUDIT-COVERAGE-V1.0.0.md) wykonać przykład po podstawieniu rzeczywistych ID, przypadek negatywny i wskazaną granicę. Rozliczyć 85/85 nazw bez player_control. Sprawdzić brak wersji i wersję 1, nieobsługiwaną wersję, pustą listę, brak pola, null, typy liczbowe i warunki trybów. Dla sześciu komend A04 porównać schemat z rzeczywistymi wymaganiami parametr po parametrze. Dla A05 wymusić odmowę na atrapie, sprawdzić zgodność błędu API oraz odrzucenie niekompletnego wyniku.

W grze wykonać minimalny dozwolony scenariusz każdej bezpiecznie dostępnej funkcji. Dla każdej zmiany stanu sprawdzić wyłączone uprawnienie i brak skutku oraz odrębnie rzeczywistą zmianę po włączeniu. Uwzględnić złożone uprawnienia, cofnięcie kamery, filtr walki, limit zdarzeń, przepełnienie i brak zasobu. Powtórzyć krytyczne operacje w menu i przy zmianie świata. Nie zaliczać odmowy jako funkcjonalnego PASS.

## T05 · A06 A20 A23 · ZenGin

Testy cyklu życia i kontrolowane sesje. Odróżnić restart procesu, zmianę świata, wczytanie tego samego świata i usunięcie celu w trakcie pracy. Objąć NPC, VOb, skan wieloklatkowy, kamerę, monitor i śledzenie. Stary identyfikator nie może skierować mutacji na inną instancję. Partie skanu muszą pochodzić z jednej generacji albo kończyć się jawnym przerwaniem. Porównać transformację i obie flagi AI przed i po zmianie kamery. Sprawdzić wyjście z aktywnym pracownikiem i przerwaniem na etapie obsługi. Bez awarii, pozostałych klawiszy i odwołań do wygasłego obiektu. Nie wymuszać ponownego użycia adresu przez modyfikację pamięci gry.

## T06 · A09 A10 A21 · Ekwipunek i handel

Po trzy pary prób naturalnych i API ze wspólnej bazy z wolną ręką, brakującym HP większym od wartości leczenia i jedną miksturą. Zmierzyć HP, maksimum, ilość i stan animacji przed oraz po ustalonym oknie. Wymagać utraty jednej sztuki i wzrostu HP bez innego źródła. Żywność oceniać oddzielnie. Przy dwóch stosach na atrapie zasymulować odmowę drugiego usunięcia. Wymagany widoczny stan częściowy i blokada dalszej automatyzacji do przywrócenia.

Użyć Invoke-TradeRuntimeTests po potwierdzeniu opcji wymiany i aktywnych uczestników. Osobno zakup, sprzedaż, anulowanie, nieaktualny wiersz i zamknięcie dialogu. Zweryfikować towar i walutę obu stron przed, podczas i po transakcji. Po anulowaniu wymagany bilans początkowy. Brak dostępnego kupca pozostaje NOT RUN.

## T07 · A07 A14 · Nawigacja

Najpierw odtworzyć zliczenia 169/187 i 170/187, 130/180 i 134/180. Następnie testy przenośne RoutePlanner, LocalPlanner, LocalAvoidance, Follow i nadzorcy. Mierzyć odstęp wzdłuż trajektorii i reakcję na utknięcie. W grze zachować bazowe trasy, ruchome przeszkody, drzwi z kluczem i bez, cel poza siecią, schody, krawędź, wodę, nieosiągalny cel, anulowanie, śmierć i zmianę celu tuż przed końcem podążania. Zapisać start, koniec, tolerancję, rzeczywiste przemieszczenie, powód i zwolnienie wejścia. Dla follow osobno czas w paśmie odległości i obecność NPC.

Po zmianie wpływającej na sterowanie zastosować zamrożone 187 przypadków i progi opisane w [walidacji](../v0.9.0/V0.9.0-NAVIGATION-VALIDATION.md), bez dobierania korzystniejszych powtórek. Przy zmianach tylko klienta wykonać powyższą regresję reprezentatywną, bez deklaracji wyniku całej macierzy.

## T08 · A08 A24 · Walka i przerwania

Odtworzyć podział 37 anulowań i 8 innych zakończeń. Test licznika dla strat 0 i dodatniej, w 1499, 1500 i 1501 ms, z tym samym oraz innym celem. Rozdzielić stronę parującą, unik i utratę HP. W Gothic II każdy tryb, w autonomous dodatkowo grupa, dystans i magia. Sprawdzić anulowanie w podejściu, ataku i odwrocie, utratę celu, pauzę, timeout i utratę pierwszego planu. W każdym zakończeniu oczekiwać nieaktywnego kontrolera, input_released, zerowych klawiszy po 120 ms i ponownie po 700 ms oraz udanego ping. Przy dostępnym sterowaniu sprawdzić kolejny obrót przez zmianę kierunku. Wcześniejsza śmierć celu wymaga osobnego przypadku. Bez strojenia taktyki.

## T09 · A16 A22 · Płynność i zasoby

Przed próbami uzgodnić budżet czasu i tolerancję pomiaru na maszynie odniesienia. Porównać czysty silnik, v0.9.5 i kandydata na tych samych ustawieniach, sprzęcie, nośniku i zapisie. Po trzy bloki w zmiennej kolejności, zimny i ciepły start. Osobno bezczynność, pierwsze parowanie, gęsta scena, kolejne strony diagnostyki, zrzut i zwykła rozgrywka. Rejestrować QPC, czas silnika, p50/p95/p99, maksimum, liczby klatek >33/50/100 ms, CPU, pracowników I/O, czas hooka i wywołania oryginalnego. Nie odejmować niesparowanych maksimów.

Oddzielić 30 kolejnych wczytań od równie długiej sesji bez wczytywania. Mierzyć pamięć prywatną, zbiór roboczy i liczbę uchwytów według typu po rozgrzaniu oraz po ustabilizowaniu każdej próby. Przypisać narastanie do właściciela przed diagnozą wycieku. Powtarzalny przyrost wyłącznie w kandydacie lub zawieszenie wymagają rozstrzygnięcia przed GO.

## T10 · A17 A18 · Dostawa

Zbudować x86 z czystej rewizji, odnotować narzędzia i gitlinks. Sprawdzić CI na dokładnym SHA. Przeliczyć każdy wpis ZIP, unikalność nazw, brak plików prywatnych, MIT i noty zależności. Powiązać DLL z wynikiem walidacji. W izolacji sprawdzić instalację, aktualizację, diagnostykę przy wyłączonej grze i po uruchomieniu, odczyt przez PowerShell i Python, gotowy scenariusz, zmianę konfiguracji wyłącznie za zgodą oraz powrót do stanu wyjściowego. Porównać PL/EN, nazwy komend, przykłady, protokół, wersję, status i odsyłacze do bieżącego pobrania.

## Decyzja

GO tylko przy jednoczesnym spełnieniu poniższych warunków. W przeciwnym razie NO-GO.

1. Zero otwartych P0/P1. A01 i A02 zamknięte dowodem z testów, łącznie z awarią i wznowieniem. Zero powtórzonych mutacji, nieuprawnionych zmian i niepotwierdzonych odtworzeń uznanych za udane.
2. 85/85 tras rozliczonych, protokół 1, wszystkie wymagane kontrole uprawnień, integralności zapisów i zwolnienia wejścia zaliczone. Bez utraty kontroli, awarii i zawieszeń przypisanych wtyczce.
3. Każdy test T01–T10 ma dowód i decyzję. Brak ERROR lub NOT RUN w krytycznej ścieżce. W pozostałych przypadkach każde odstępstwo ma opis skutku i jawną decyzję właściciela. Ograniczenia nie zmieniają się w PASS.
4. Spełnione wcześniej zatwierdzone progi regresji i wydajności, zgodny manifest, udany test użytkownika, zielone CI i przywrócone środowisko. GO techniczne nie stanowi zgody na publikację.
