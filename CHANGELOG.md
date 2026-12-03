[🇵🇱 Polski](CHANGELOG.md) | [🇬🇧 English](CHANGELOG.en.md)

# Dziennik zmian

## v0.4.0 — lokalny kandydat (nieopublikowany)

- Wynik combat_dodge raportuje pozycję i obrażenia z obserwacji trwającej do 250 ms po przetworzeniu klatki. effect_confirmed potwierdza ruch większy niż 1 jednostka bez obrażeń w tym oknie; nie potwierdza uniknięcia konkretnego ataku.
- Rozdzielono unik od parowania: `combat_dodge` wysyła teraz jedną klatkę ruchu wstecz `GAME_DOWN` bez `GAME_ACTION`. Samo przyjęcie wejścia nie oznacza potwierdzonego uniknięcia obrażeń.
- `combat_engage` wstrzymuje kolejną próbę, gdy fight move gracza wskazuje atak, obronę lub odzyskiwanie po trafieniu; status udostępnia `action_state:"waiting_for_player_recovery"`, a oczekiwanie nie zużywa próby ataku. Na wcześniejszej DLL 50550C81 runtime pokonał Goblina czterema trafieniami w czterech próbach, w 6,991 s i 100 klatkach AI; gracz zachował 40/40 HP, a wejście zwolniono. Stan odzyskiwania zaobserwowano w 1/15 próbek.
- Bieżąca DLL D3941B21 przetworzyła bezpośrednie `combat_block` jako `GAME_PARADE` przez 4 klatki AI i zwolniła wejście. W stanie celu `PREHIT` nie zaobserwowano obrony; następne trafienie zadało 5 HP przy `victim_defending_at_resolution:false`. Skuteczność bloku pozostaje niepotwierdzona.
- Rozszerzono API z 57 do 75 komend, zachowując protokół 1 i dotychczasowe formaty żądań. Dodano diagnostykę walki i historii obrażeń, działania bojowe, ograniczony kontroler `combat_engage`, odczyt stanu handlu i obiektów interaktywnych, inspekcję triggerów oraz operacje wyposażenia i upuszczania przedmiotów.
- Dodano lokalny runner sekwencji testowych z walidacją JSON, asercjami, odwołaniami do wcześniejszych odpowiedzi, limitami czasu i blokadą mutacji bez `-AllowMutations`. Runner obejmuje także komendy handlu; transfer, commit i cancel są jawnie blokowane bez `-AllowMutations`.
- Dodano klientowy `Invoke-DevBridgeRoute.ps1` do przejścia po trasie grafowej segment po segmencie z jawnym `-Execute -AllowControl`, limitem waypointów i raportem pomiarów. Nie zapewnia pathfindingu fizycznego ani omijania przeszkód.
- Rozszerzono `Watch-DevBridgeSession.ps1` o pasywną korelację żądań i odpowiedzi API według identyfikatora oraz terminu, raportowanie anulowania/timeoutu i opcjonalne wskazówki z logów. Flaga `-ProbeApi` włącza okresowy, tylko odczytowy `ping`, z poszanowaniem blokady i istniejącego żądania; bez niej watcher pozostaje pasywny. Runtime na DLL 43D4 potwierdził odpowiedź z tym samym ID, wersją 0.4.0 i `world_ready:true` po 575 ms, a także wykrycie zakończenia śledzonego PID. Timeout `save_load` ani pingu jest opisywany jako timeout API, a nie potwierdzone zawieszenie; watcher nie steruje procesem.
- Rozszerzono bufor zdarzeń o hook `oCNpc::OnDamage`, obsługę prób i wyników działań bojowych oraz próbkowane zmiany ekwipunku i wyposażenia. Pojemność można ustawić w zakresie 32–2048 wpisów (domyślnie 256); rejestrowanie pozostaje częściowe.
- Podczas rejestrowania udane inspekcje `mob_inspect`/`lock_state`, `mover_inspect` i `trigger_inspect` zapisują `world.mob_observed`, `world.mover_observed` i `world.trigger_observed` w trybie `result_observation`. `mob_inspect` raportuje skonfigurowany cel triggera oraz wynik jego rozwiązania po nazwie. Są to snapshoty na żądanie, bez nowych komend API i bez ciągłego monitorowania.
- Dodano domyślnie wyłączone `allow_combat_control`. Bezpośrednie wyzwalanie triggera, wytrychy, pełne kolejki percepcji NPC i autonomiczne omijanie przeszkód pozostają poza zakresem.
- Testy automatyczne zaliczyły routing i zgodność 75 nazw komend, kompatybilność wsteczną, blokadę klienta, walidację runnera, testy watcher i porównanie snapshotów. W uruchomionym Gothicu sekwencja odczytowa przeszła 7/7; osobny test celowo niespełnionej asercji zwrócił oczekiwany `FAIL`. Nie jest to semantyczne wykonanie wszystkich komend w silniku.
- Na wcześniejszej DLL 3A2E (`3A2E0E89E05F7F3F9D9C20F1260D54E187FF4A2E3DB19BE637D5A54799D48113`) `combat_engage` pokonał Goblina: 20→0 HP przez cztery potwierdzone trafienia w 22 próbach; bohater przeżył 40→25 HP. Na bieżącej DLL 43D4 kontroler pokonał `YGOBBO_GREEN` (20→0) w dwóch trafieniach i dwóch próbach, w 10.573 s; bohater pozostał 40/40, `input_released:true`, a hook `oCNpc::OnDamage` potwierdził 15 HP i 5 HP obrażeń. Osobny test `first_hit` na 43D4 potwierdził kontratak Goblina za 5 HP; po zakończeniu kontrolera przeciwnik zadał łącznie osiem trafień i zabił postać (40→0). Żaden wpis nie rozstrzygnął obrażeń przy `victim_defending_at_resolution:true`, więc skuteczność bloku pozostaje niepotwierdzona. Sekwencja `combat-smoke.pl.json` na 43D4 przeszła 8/8: jedno trafienie sztyletem obniżyło HP SHEEP 10→5, `reason:first_hit`, 249 klatek AI i wejście zwolnione. Na 43D4 anulowanie aktywnego kontrolera przed atakiem oraz timeout 5 s zakończyły się z `input_released:true`, niezmienionym HP 40/40 i działającym kolejnym `ping`. Unik pozostaje niepotwierdzony.
- W testbedzie wcześniejsze testy potwierdziły wyposażenie, dobycie, schowanie, zdjęcie sztyletu po schowaniu i upuszczenie; `inventory_unequip` nie zdejmuje broni, dopóki pozostaje ona w dłoni. Na 43D4 sekwencja `equipment-change.pl.json` przeszła 7/7: equip, draw, sheath i unequip potwierdzono odczytami stanu silnika, a końcowa inwentaryzacja nadal zawierała jeden sztylet. Bez zapisu gry.
- Jedna trasa obejmująca dwa kolejne odcinki WayNetu zakończyła się `target_reached` na obu odcinkach z `input_released:true`. Osobna próba w rejonie goblina zakończyła się `movement_stalled`; droga grafowa nie zapewnia fizycznej przechodniości ani bezpieczeństwa.
- W watcherze potwierdzono obserwację działającej sesji i zakończenia śledzonego PID. Regresja na izolowanym procesie-fixture potwierdziła rozpoznanie przeterminowanego żądania, odróżnienie możliwego ładowania od jawnie zaobserwowanego stanu oraz raportowanie wskazówek i błędów z logu; watcher pozostawił żądanie bez zmian. W uruchomionym testbedzie zwykła interakcja `GAME_ACTION` z touchplate otworzyła powiązany mover: `mob_inspect` potwierdził cel `EVT_XARDAS_SECRET_01`, zdarzenie potwierdziło powiązanie gracza z obiektem, a mover osiągnął klatkę 1/1 i przesunął się o 580 jednostek. Dziennik zawierał snapshoty przed i po interakcji; nie zapisano gry. Handel obsługuje transfer i commit/cancel; anulowanie sprzedaży może być niedostępne, gdy złoto otrzymane za przedmiot nie wystarcza na transfer odwrotny.
- Bieżąca lokalna skompilowana kandydatka DLL x86 (2026-12-03): SHA-256 `D3941B2185BA579F1030182818B29ECDE5D1BB2A31027BC274161C853EB92EBF`. Na tej DLL potwierdzono przetworzenie bezpośredniego `combat_block` przez 4 klatki AI i zwolnienie wejścia; skutecznej obrony nie potwierdzono. Pokonanie celu przez `combat_engage` potwierdzono na wcześniejszej DLL 50550C81. Ruch `combat_dodge` o 3.502 jednostki potwierdzono na wcześniejszej DLL 46A467; skuteczność uniku przed konkretnym atakiem pozostaje niepotwierdzona. Pozostałe moduły są w trakcie weryfikacji. Nie wykonano porównywalnego benchmarku.
- Kandydat i paczka pozostają lokalne; nie utworzono taga ani wydania publicznego.

## v0.3.0 — 2026-12-01 (Pre-release)

- Rozszerzono API z 31 do 57 komend, zachowując protokół 1 i zgodność dotychczasowych żądań. Nowe obszary obejmują stan gry i menu, bezpieczne operacje na zapisach, dialogi i ich historię, interakcje ze światem i ekwipunkiem oraz bufor zdarzeń runtime.
- Operacje zmieniające stan wymagają osobnych uprawnień, domyślnie wyłączonych. Wczytywanie i nadpisywanie zapisów wymagają potwierdzenia slotu.
- Zweryfikowana DLL Windows x86: SHA-256 `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. W izolowanym Gothicu II 2.6 (fix) z Union 1.0M potwierdzono jej załadowanie i `ping` zgłaszający wersję `0.3.0` oraz protokół `1`.
- Automatyczny test protokołu, używając klienta z paczki i mock routingu ze źródeł, zaliczył 57 nazw komend, pola payloadu, typy JSON, potwierdzenie slotu, deadline, anulowanie i kolejny `ping`. Nie jest to semantyczne wykonanie wszystkich 57 komend w silniku. Siedem kontroli zgodności klienta i test współbieżności blokady również przeszły.
- Instalacja bezpośrednio z paczki w testbedzie potwierdziła komunikację, menu, odczyt i operacje na własnych zapisach testowych, rzeczywisty dialog z Xardasem oraz przywrócenie sterowania. Interakcję z łóżkiem sprawdzono przez zwykły hook AI gracza; diagnostyka potwierdziła zmianę stanu ciała i powiązanie z obiektem.
- Trasę ruchu obejmującą 22 odcinki WayNetu sprawdzono na wcześniejszej DLL 0A74. Nie powtarzano jej na finalnej DLL, więc wynik nie jest przypisywany tej kompilacji.
- Paczka dystrybucyjna zawiera 29 wymaganych plików: komplet dokumentacji PL/EN, klienta, skrypty użytkowe i wszystkie noty licencyjne. Test mock wymagający `src/*.ipp` pozostaje wyłącznie w checkoutcie źródeł.
- Ograniczenia: sterowanie boczne jest eksperymentalne; `player_walk_to` nie omija przeszkód; klasyfikacja menu wyboru snu jako widoku `PC_HERO` jest niedoskonała. Bufor zdarzeń zapewnia częściową obsługę i nie śledzi niezawodnie wszystkich śmierci/obrażeń NPC, triggerów, zmian moverów ani dziennika.
- Nie wykonano benchmarku finalnej DLL. Wcześniejsze pomiary dotyczą starszych buildów i nie opisują wydajności tej kompilacji.

## Historyczny etap rozwoju v0.3.0 — build 0A74

- Rozszerzono API z 31 do 57 komend, zachowując protokół 1 i formaty dotychczasowych żądań.
- Dodano diagnostykę stanu gry poza światem, niezależne od języka odczyty i sterowanie menu, obsługę metadanych i operacji zapisów, odczyt/obsługę dialogów, interakcje ze światem i ekwipunkiem oraz ograniczony bufor zdarzeń runtime.
- Nowe operacje zmieniające stan wymagają osobnych lokalnych uprawnień, domyślnie wyłączonych; ładowanie i nadpisywanie slotu wymagają potwierdzenia numeru slotu.
- Dodano lokalne skrypty PowerShell do zbierania snapshotów i porównywania stanu przed i po wczytaniu. Dane niedostępne są raportowane osobno od różnic.
- Poprawiono rozpoznawanie widocznego widoku dialogu, blokadę interakcji przy zablokowanym ruchu gracza, walidację parametrów stron i kursora zdarzeń oraz koszt próbkowania tekstu dialogu, gdy rejestrowanie jest wyłączone.
- Ujednolicono pole `ok` odpowiedzi operacji zapisu z ich statusem i ograniczono `menu_back` do aktywnych menu po timeoutcie próby wysłania Escape w rozgrywce.
- Zoptymalizowano wyszukiwanie VObów: nazwy są konwertowane dopiero przy filtrze nazwy, a odległość obliczana dopiero dla pasujących obiektów. Na lokalnej DLL skan 23 605 węzłów nie przekroczył budżetu czasu.
- W tym wcześniejszym buildzie `npc_interact` wysyłało `EV_ASK` do kolejki NPC, ale samo przyjęcie zdarzenia nie rozpoczynało dialogu. Późniejsze lokalne kompilacje zastąpiły ten mechanizm zwykłym wejściem `GAME_ACTION`; wynik finalnej DLL opisano wyżej.
- DLL z tego wcześniejszego etapu: SHA-256 `0A74B8CFEA964E71D9DE3BFE4293B21CAAA03DED559AA3FFA2BC9AA2A5EE1A82`. Test protokołu i klienta zaliczył wszystkie 31 dotychczasowych i 26 nowych nazw komend, zachowanie typów payloadu JSON, termin żądania, anulowanie i ping po anulowaniu.
- W działającym Gothicu wczytano istniejący zapis `przygotowany zapis testowy` przez `Spiel laden` i `savegame1`, bez rozpoczęcia nowej gry ani zapisywania. Na tej DLL rzeczywistym wejściem bohater dotarł do 22 kolejnych węzłów WayNetu; wszystkie odcinki zwróciły `target_reached` i `input_released:true`. Monitor zebrał 24 próbki przez 5,956 s; nie wykryto zastoju. Użytkownikowski zapis pozostał niezmieniony.
- `menu_back` z menu wczytywania zwróciło `engine_handled:true`, a następny odczyt potwierdził powrót do `MENU_MAIN`. Wczytano agentowy zapis testowy w `savegame5`, przeprowadzono bohatera 240,708 jednostki do `ITPL_MUSHROOM_01`, a po `item_pickup` ekwipunek potwierdził `Dunkelpilz` (`amount:1`). Nie zapisano zmienionego stanu gry.
- `npc_interact` w zasięgu 191,8 jednostki ustawiło łącze uczestników, ale `dialogue_state` pozostał nieaktywny, a Xardas wykonywał `ZS_READ_BOOKSTAND`. Wczytany agentowy zapis `savegame5` nie zawierał w pobliżu rozmówcy z dostępną rozmową: skan znalazł 11 NPC, w tym zwierzęta i wrogie stworzenia, a Xardas był 4452 jednostki od bohatera. Pobliskie `vob_interact` otrzymało `interaction_unavailable` od silnika. `journal_read` zwrócił jeden aktywny wpis zadania.
- `inventory_use` przetestowano na podniesionym `ITPL_MUSHROOM_01`: pierwsze żądanie z niedopasowanym `name_id` odrzucono, a żądanie z samym `instance_id` przyjął silnik (`engine_accepted:true`). Ponowny `inventory_list` potwierdził usunięcie jedynego przedmiotu; tego stanu nie zapisano. Na finalnej DLL 0A74 utworzono osobny zapis w pustym `savegame6`, wykonano `player_move forward` (261,793 jednostki / 61 klatek AI / 1010 ms, `input_released:true`), wczytano go przez menu główne i porównano snapshoty: `matched`, 125 zgodności, 0 różnic, 0 niedostępnych pól i 12 spełnionych oczekiwań. Wszystkie 30 plików zapisów `savegame1`–`savegame5`, w tym zapis użytkownika, pozostały niezmienione.
- W pojedynczej parze rozgrzanych próbek menu głównego (30 s każda, po 30 s rozgrzewki) proces Gothica zużył 2,203 s CPU bez DLL i 2,375 s z 0A74 (7,34% vs 7,92% jednego logicznego rdzenia). Końcowe private bytes wyniosły 218 456 064 bez DLL i 223 866 880 z DLL. Pomiar obejmuje cały proces gry, nie izoluje pluginu ani aktywnego monitorowania; ruch boczny pluginem pozostaje niepotwierdzony.
- W chwili wykonania testów builda 0A74 wydanie nie było jeszcze opublikowane. Szczegóły zakresu testów i ograniczeń opisuje [raport środowiska testowego](docs/TESTBED-STATUS.md).

## 0.2.0 — 2026-11-27 (wydanie przedpremierowe)

- Rozszerzono API o limitowane wyszukiwanie i hierarchię VObów, diagnostykę NPC oraz szczegółowy stan bohatera i jego kolizji.
- Dodano inspekcję waypointów, lokalnego grafu WayNetu, wykrywanie odizolowanych i niespójnych połączeń oraz trasę wyznaczaną ograniczonym algorytmem Dijkstry. Wynik grafowy jawnie nie potwierdza fizycznej przechodniości.
- Dodano wyszukiwanie i typowany, ograniczony odczyt symboli Daedalusa; plugin nie zapisuje dowolnych zmiennych.
- Dodano odczyt stanu zCMovera i ograniczone monitorowanie bohatera, NPC lub movera z limitem czasu, próbek, anulowaniem i obsługą braku postępu.
- Dodano screenshot bieżącej klatki renderera do kontrolowanego katalogu wymiany w formacie TGA.
- Dodano opcjonalne komendy player_teleport, player_turn, player_move i player_walk_to. Są domyślnie wyłączone i zawsze przywracają poprzedni stan wejścia po zakończeniu operacji.
- Komendy ruchu podają wejście przed przetworzeniem AI gracza i raportują liczbę klatek AI (`control_ai_frames`), aby klient mógł odróżnić obsługę żądania od rzeczywistego ruchu.
- Dodano skrypt regresyjny sterowania postacią, który wykrywa wolny kierunek i sprawdza rzeczywisty ruch oraz dojście do celu w sterowalnym świecie.
- Zachowano protokół 1 i istniejące komendy v0.1.1; klient PowerShell akceptuje nowe nazwy komend.
- Końcowy przegląd źródeł wykrył, że skonfigurowane int będące zmienną klasową nie mają kontekstu instancji wymaganego przez GetValue/SetValue. Weryfikacja scenario_start i scenario_status odrzuca teraz takie symbole jako configured_symbol_type_mismatch; kolejka nadal musi być zapisywalna.
- Poprawiono normalizację poziomego kierunku przed SetHeadingAtWorld, aby wektor celu nie zniekształcał orientacji bohatera.
- Finalna DLL Windows x86: SHA-256 B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4. Na tym pliku zaliczono 11/11 testów runtime i 7/7 testów zgodności wstecznej.
- Na finalnej DLL odczytano globalne symbole float, string i tablice, bezpiecznie odrzucono classvar jako symbol kolejki i statusu, a poprawny globalny int zadziałał jako kolejka i status. player_turn zmienił kierunek na [1,0,0] i przywrócił wcześniejszy; player_teleport przesunął bohatera o 100 jednostek X i wrócił do pozycji początkowej.
- mover_inspect zwrócił stan istniejącego zCMover, a monitor próbkował Xardasa i mover w czterech próbkach. screenshot zapisał poprawny obraz TGA 800×600×32; plik został zweryfikowany wizualnie i usunięty z testbedu.
- vob_hierarchy zwrócił prawidłowe dane celu, ale bez przodków i dzieci w testowanym świecie; nie potwierdzono niepustej relacji drzewa.
- Hook ruchu na finalnej DLL otrzymał wejście przez 74 klatki AI w scenie dialogowej, lecz distance_moved wyniósł 0,023 jednostki; wejście zostało zwolnione. Późniejszy test na wczytanym zewnętrznym zapisie potwierdził player_move forward (178,11 jednostki / 713 ms), dojście player_walk_to do dwóch celów oraz movement_stalled na stromym stoku (188,71 jednostki ruchu, 96,12 jednostki do celu, input_released=true). Na otwartym podłożu testy strafe pluginu przez 87 i 83 klatki AI nie zmieniły X/Z (distance_moved 0,092 i 0,108, wyłącznie zmiana Y); wejście zostało zwolnione. Następnie ręczne przytrzymanie zwykłych klawiszy Strafe Left i Strafe Right w tym samym profilu i miejscu przesunęło bohatera odpowiednio o około +351 i −659 jednostek osi X. Ruch silnika działał, a ograniczenie dotyczy ścieżki wejścia pluginu; player_move strafe pozostaje eksperymentalne.
- Rozbieżność około 74,646 jednostki pomiędzy końcową pozycją jednej odpowiedzi ruchu i późniejszym player_state sprawdzono w kodzie: obie komendy odczytują tę samą pozycję świata VOba i stosują normę euklidesową. Dodatkowy wektor jest niemal dokładnie równoległy do poprzedniego ruchu i odpowiada około 0,30 s chodu przy zmierzonej prędkości. Jest zgodny z odczytem późniejszego stanu świata; dokładny odstęp czasu i stan wejścia nie zostały zapisane, więc konkretnej przyczyny nie da się potwierdzić. Nie znaleziono dowodu na błąd pomiaru.
- Przy domyślnej konfiguracji ping zgłosił sterowanie wyłączone, a player_move otrzymało capability_disabled.
- Test anulowania długiego monitorowania zwrócił timeout, usunął aktywne żądanie i pozostawił działający ping. Jedyny pomiar wydajności z pełnymi danymi w lokalnym dzienniku wykonano na porównawczej DLL SHA-256 `89B34B07E6A8F3813B7284D71F8B90FCA300DCA18AB9D0EE230CF8A5311D43F5`, a nie na finalnej DLL B28: w 15-sekundowym pomiarze bezczynności Gothica zużycie CPU wyniosło 15,406 s / 15,025 s czasu ściennego (102,54% jednego rdzenia), a pamięć 392,5→393,5 MiB; bez pluginu 15,031 s / 15,039 s (99,95%), pamięć 388,1→386,8 MiB. Podczas ośmiu skanów VObów zanotowano 13,347 s czasu łącznego, średnio 1 662 ms na żądanie, 97,51% jednego rdzenia i średnio 16 816 węzłów; czas żądania obejmował uruchomienie osobnego klienta PowerShell. Wyniki nie izolują narzutu pluginu. Nie ma porównywalnego pomiaru wydajności dla DLL B28, więc liczb z innych prób nie przypisujemy finalnemu plikowi.
- Finalna DLL B28 potwierdziła ruch do przodu, dojście do celów i wykrywanie zatrzymania; zwykłe klawisze pozwalały chodzić w bok, choć strafe pluginu nie zmieniał X/Z. Ograniczenie ruchu bocznego pozostaje eksperymentalne; przyczyny dodatkowego przesunięcia między odczytami pozycji nie potwierdzono.
- Opublikowano [v0.2.0 jako Pre-release](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.2.0). Tag źródłowy pozostał przypięty do historycznego commita; późniejsze dokumenty z gałęzi `main` i paczka dystrybucyjna są aktualizowane bez przepisywania tagu. Aktualną sumę ZIP publikuje plik `SHA256SUMS-v0.2.0.txt`. DLL zachowuje SHA-256 `B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4`.

## 0.1.1 — 2026-11-26 (wydanie przedpremierowe, pakiet zweryfikowany)

- Rozdzielono wymagania uruchamiania gotowej DLL i kompilacji ze źródeł; dodano bezpośredni odnośnik do wydania oraz praktyczne zastosowania pluginu.
- Uzupełniono dokumentację protokołu o wszystkie kody błędów, odrzucenia bez `response.json`, terminy, anulowanie, przywracanie kamery, ponawianie scenariuszy i wczytywanie konfiguracji.
- Zabezpieczono `client.lock`, aby klient, który nie uzyskał blokady, nie usuwał pliku należącego do innego procesu.
- Dodano sprawdzanie, czy skonfigurowane symbole Daedalusa są zmiennymi całkowitoliczbowymi o jednym elemencie, a symbol kolejki nie jest stałą.
- Dodano regresyjny test współbieżnych klientów; tag i wydanie `v0.1.0` pozostają bez zmian.
- Zweryfikowano DLL w działającym Gothic II 2.6 (fix) z Union 1.0M: `ping`, `vob`, `raycast`, `surface_grid`, `camera_get` i bezpieczne `camera_restore`; protokół pozostaje w wersji 1.
- Testy parsera Daedalusa potwierdziły odczyt skalarnego `int`, poprawny zapis i ponowny odczyt testowej kolejki oraz odrzucenie stałej i symbolu instancji przez właściwe kody błędów.
- SHA-256 lokalnej kompilacji kandydackiej Windows x86: `C4E8213AE394352550FF31709A83E6FEA8FC6118CCDA7435554BE47AB552644A`.

## Aktualizacja dokumentacji — 2026-11-26

- Ustawiono polski jako domyślny język dokumentacji publicznej i dodano pełne wersje angielskie z przełącznikami języka.
- Dodano polską i angielską dokumentację API oraz odizolowanego środowiska testowego.

## 0.1.0 Public Preview — 2026-11-26

- Pierwsze samodzielne publiczne wydanie preview dla Gothic II: Noc Kruka (x86).
- Zachowano inspekcję VObów, pojedyncze i seryjne raycasty, siatkę powierzchni oraz odczyt i sterowanie kamerą.
- Dodano wersję protokołu 1, raportowanie capabilities, ustrukturyzowane kody błędów, terminy żądań, znaczniki anulowania i dzienniki diagnostyczne.
- Zmiany kamery i scenariuszy wymagają jawnego włączenia w lokalnym pliku konfiguracji katalogu głównego gry.
- Dodano kontrolę zmiany świata i bezpieczne przywracanie kamery, gdy świat lub kamera są niedostępne albo zostały zastąpione.
- Usunięto wbudowane, zależne od konkretnego środowiska nazwy scenariuszy i symbole.
- Dodano niezależny system kompilacji CMake, instrukcję instalacji, dokumentację API i informacje o licencjach stron trzecich.

### Znane ograniczenia wydania preview

- Obsługiwana i kompilowana jest wyłącznie wersja Gothic II: Noc Kruka.
- Podstawowe działanie sprawdzono z Gothic II 2.6 (fix) i Union 1.0M w odizolowanym środowisku testowym; inne konfiguracje wymagają osobnej weryfikacji.
- Krótki pomiar bezczynności nie wykazał mierzalnego narzutu w testowanej scenie; nie jest to długotrwały ani międzyplatformowy benchmark.
- Wysyłanie scenariuszy wymaga lokalnie skonfigurowanego symbolu całkowitoliczbowego Daedalusa i pozostaje domyślnie wyłączone.
- Sterowanie kamerą wymaga jawnego lokalnego włączenia; zapisane ustawienia można przywrócić tylko wtedy, gdy pierwotny świat i kamera są nadal dostępne.
