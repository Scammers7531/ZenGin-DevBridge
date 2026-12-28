[🇵🇱 Polski](AUDIT-V1.0.0.md) | [🇬🇧 English](AUDIT-V1.0.0.en.md)

# Niezależny audyt przed v1.0.0

**NO-GO dla v1.0.0.** Najpierw należy rozstrzygnąć ryzyko powtórzenia mutacji przez DLL (A01) i usunąć przedwczesne rozliczanie niepotwierdzonych działań przez zestaw testów (A02). Odtworzenie po błędzie musi chronić także następnego klienta. Nie potwierdzono utraty zapisów ani awarii P0. Werdykt dotyczy gotowości do nowego wydania. Nie zmienia statusu opublikowanej v0.9.5.

[24 ustalenia](AUDIT-FINDINGS-V1.0.0.md) · [Pokrycie](AUDIT-COVERAGE-V1.0.0.md) · [Plan napraw](AUDIT-REMEDIATION-PLAN-V1.0.0.md) · [Plan testów](AUDIT-TEST-PLAN-V1.0.0.md)

| P0 | P1 | P2 | P3 | P4 |
|---:|---:|---:|---:|---:|
| 0 | 2 | 17 | 4 | 1 |

## Podstawa i ograniczenia

Audytowany `main` to `323e4777d68d2a3fb14f7d8e69a4b09b0afd20a2`. Poprzedza go merge `6a68494` oznaczony v0.9.5. [CI #209](https://github.com/Scammers7531/ZenGin-DevBridge/actions/runs/51837013398) dla bazy zakończyło się pomyślnie. To stan wejściowy. Przejrzano historię, wpisy Git, przepływy kodu C++ i PowerShell, kontrakty, testy, raporty i zachowane wyniki. Indeks obejmuje 257 ścieżek, w tym 35 w src, 18 w client i 73 w tests. Macierz odróżnia inwentaryzację od przeglądu konkretnej funkcji.

Lokalnie wykonano kontrole katalogu i schematów, dwie próby testu odzyskiwania klienta, analizę archiwum i ponowne zliczenie danych. Nie uruchamiano gry ani nowej kompilacji. Przy około 2,02 GiB wolnego miejsca i progu 2 GiB zapas nie wystarczał na bezpieczne odtworzenie warunków. Nie zmniejszano progu. Dowody z gry są historyczne. Nazwy plików lokalnych służą właścicielowi do odtworzenia obliczeń. Publiczna kopia nie zawiera prywatnych danych.

Przegląd bezpieczeństwa objął ochronę danych, granice typów, kontrolę uprawnień, poprawność obsługi błędów i testy zabezpieczeń. Bez prób ofensywnych. Nie dowiedziono braku błędów pamięci, zakleszczeń ani nieokreślonych zachowań. Nie wykonano analizy binarnej wszystkich adresów, profilowania sterty, śledzenia właścicieli uchwytów ani przeglądu wnętrza SDK i biblioteki JSON. Brak dowodu wykonania oznacza brak weryfikacji.

## Architektura i cykl życia

`Plugin_g2a.cpp` włącza nagłówki niezależnych algorytmów przed HOOKSPACE, ogranicza wariant do G2A i włącza `Plugin.ipp`. Dzięki temu algorytmy mają testy bez gry. Warstwa silnika dzieli stan w jednej jednostce translacji. `Lifecycle.ipp` (6786 wierszy) obejmuje zdarzenia, walkę, menu, zapis, handel i przygotowanie testów. `Diagnostics.ipp` (4628) łączy uchwyty, obserwację i sterowanie. `Plugin.ipp` (2371) zawiera obsługę plików, pętlę, hooki i dyspozytor. Istotna konsekwencja sprzężenia to różne reguły ważności świata i kończenia operacji, np. A20 i A23. Ograniczyć zmiany do wspólnych warunków, które faktycznie się różnią. Nie ma podstaw do przepisania kontrolerów. Brak odwołań tekstowych nie dowodzi martwego kodu przy hookach, callbackach i makrach. Nie wskazano kodu do usunięcia.

W przypiętym Gothic API G2A `oGame.h:145–146` wskazuje LoadGame (0x006C65A0) i LoadSavegame (0x006C67D0), `oWorld.h:44` RemoveVob (0x007800C0). Mostki SIGNATURE_OF w Plugin:2224–2252 i Diagnostics:1228–1244 odpowiadają argumentom nagłówków z self i pomocniczym EDX w __fastcall x86. Głębokość rozróżnia zagnieżdżone wczytania. Numer ukończenia rośnie po normalnym wyjściu, co samo nie potwierdza właściwego zapisu. Zgodność deklaracji nie poświadcza ABI każdego EXE ani dynamicznego vdf_fexists (__cdecl w AudiovisualDiagnostics:13–15).

Rejestr dwóch map unieważnia usuwany VOb przed wywołaniem oryginalnym, ogranicza kolejkę do 4096 i zeruje mapy po zmianie generacji. Są trzy poziomy rozpoznania obiektu. Pełne wymusza enumerację, zwykłe korzysta z krótkiej migawki, śledzone ufa rejestrowi i hookowi usunięcia. Sprawdzenie klasy przed rzutowaniem NPC przy rozpoczęciu walki jest widoczne w Lifecycle:1691–1697. Typ pochodny nie potwierdza roli obiektu w niestandardowym modzie. Nie zweryfikowano alternatywnych ścieżek usuwania, ponownego użycia pamięci, końca procesu z pracą w toku ani wszystkich własności komunikatów przekazanych do OnMessage. T05 wymaga osobnego sprawdzenia tych granic.

## IPC i klienci

Żądania z nadmiernym rozmiarem, wadliwym JSON lub nieprawidłową tożsamością pracownik odrzuca i próbuje usunąć bez zwykłej odpowiedzi (Plugin:1503–1553). Brak odpowiedzi pozostaje dla klienta niejednoznaczny. Odczyt do 65536 bajtów i publikacja odpowiedzi przez plik tymczasowy trafiają do pracowników. Flagi zakończenia przekazują wynik do wątku gry z synchronizacją release/acquire. Funkcje silnika pozostają po stronie hooków. Pompa w Plugin:2169–2222 stosuje osłonę przed ponownym wejściem na tym samym wątku. To nie jest blokada pomiędzy wątkami. Wyjątki etapów są logowane, a samo runStage nie zwalnia wejścia. Sprawdzić wyjścia awaryjne poszczególnych operacji. Skany, ruch i monitor są obsługiwane priorytetowo przed nowym odczytem. Podczas walki działa osobna lista dozwolonych komend. Anulowanie przez plik i combat_cancel to różne ścieżki.

v0.9.5 udostępnia wspólną politykę oczekiwania 10 s po anulowaniu, 8 s marginesu procesu potomnego i 3 s dla sondy. To poprawia obsługę spóźnionych odpowiedzi. Dawny komunikat o 3 s w regresji nawigacji nie jest pomiarem końcowego klienta. Query zachowuje nieprzetworzone żądanie, sprawdza właściciela blokady, zapisuje niepotwierdzoną mutację i nie wysyła jej ponownie automatycznie. A01 dotyczy ponownego podjęcia po stronie DLL. A02 i A12 dotyczą rozliczenia wyniku. Dwa lokalne ERROR w atrapie (A11) nie dowodzą awarii hooka. Udana próba opóźnienia 4,2 s nie zamyka ścieżek wyjątku.

Invoke-DevBridgeTestSequence:146–214,386–521,605–631 oddziela definicje, typy i warunki od sprawdzenia świata po nazwie i generacji. TestSuite:123–168,216–245 przechowuje odciski per slot i sprawdza wynik wczytania. Route:92–145 ogranicza czas odcinka pozostałym budżetem. Replay:23–29 wymaga udanego oryginału i zgodnego skrótu sekwencji. Python deleguje trzy odczyty do pwsh i sprawdza typ ok. Narzędzia zdrowia procesu, porównań, profili, śledzenia, eksportu i instalacji zindeksowano. Nie wykonano wszystkich ich kombinacji, wznowień i ścieżek anulowania. Zachowanie po awarii wymaga T01–T03 oraz weryfikacji rzeczywistych raportów JSON.

## API, ochrona i diagnostyka

85 rozłącznych tras, 85 nazw w katalogu i klientach. 86 kluczy capabilities obejmuje zbiorczy player_control. Protokół 1 jest domyślny bez pola wersji. Obie kontrole Node przeszły. Porównanie sprawdza m.in. nazwy w obu API, część typów, granice i uprawnienia. Nie dowodzi zgodności semantycznej (A04, A05, A19). Konfiguracja przykładowa wyłącza dziesięć uprawnień i nie dopuszcza symboli testowych. Zależności są łączone, np. npc_interact wymaga dialogów i interakcji. camera_restore pozostaje dostępne do zwalniania. events_start i events_stop zmieniają obserwację. monitor i screenshot wymagają zgody runnera mimo klasyfikacji odczytu. Do katalogu nie wolno sprowadzać wszystkich kontroli stanu.

- [v0.8.5](../v0.8.5/V0.8.5-EXTENDED-VALIDATION.md) używa natywnej v0.8.0. Przeliczenie 85 wierszy daje 53 z OK, 45 z odmową, 11 z opisem skutku. Kategorie nakładają się. Raportowane 118 z 217 wystąpień bez ścisłego typu jest historycznym wynikiem. Nie przenoszę go jako pomiaru obecnych schematów. Pierwszą instalację potwierdzono historycznie, bez ponowienia na bieżącym ZIP.
- C2 (DLL 2D9B68A2) w regress-c2.log L4–88 daje 47 OK, 27 capability_disabled, 1 configured_symbol_missing, 4 vob_not_found, 3 menu_unavailable i 3 invalid_request. Wszystkie 85 oznaczono jako zgodne ze schematem. Dodatkowe 6 odmów i późniejszy ping L90–96 potwierdzają ciągłość sesji. Zestaw ograniczony i wcześniejsza macierz wielosesyjna mają różne warunki. Różnica 53 i 47 nie jest miarą regresji.
- C2 L102–120 obejmuje zmianę siły z odczytem i cofnięciem, ruch o 276 jednostek, zgłoszenie obrotu, kamerę, ilość jabłek przed i po wyrzuceniu oraz podniesieniu, stan broni, trafienie i anulowanie. Badanie obrotu sprawdza ok bez kąta końcowego. Wynik zbiorczy odczytów nie weryfikuje prawdziwości każdego pola. Dla leczenia pozostaje FAIL, dla handlu NOT RUN. Nie można z nich wywnioskować ani pełnej sprawności, ani pewnej wady silnika.

Lifecycle:4742–4780 wymaga potwierdzeń menu. Zajęty slot wymaga overwrite i zgodnego numeru. Status wczytania i metadane muszą być uzupełnione niezależnym stanem gry. test_setup kontroluje konfigurację, zajętość kontrolerów, życie gracza, symbol, typ, zmienność i indeks (6354–6376,6507–6522). Rejestr ma limit 128 i cofa od końca. Wynik restore z ok=true może zawierać not_restored_setup_ids. Odtworzenie przedmiotu tworzy nową instancję. Po skutkach skryptowych wymagać wczytania bazy. A21 dotyczy błędu między dwiema zmianami.

Zdarzenia mają pojemność domyślną 256, maksymalną 2048, historia i indeks obrażeń po 128. Brak wpisu po przepełnieniu nie dowodzi braku skutku. ScriptDiagnostics:82–144 indeksuje partiami po 512 symboli i ogranicza czas, filtr i liczbę wywołań. Monitorowanie próbkuje. Zasięg dźwięku, projekcja i istnienie zasobu nie poświadczają słyszalności, widoczności ani poprawnego odtworzenia. Raycast i siatka używają limitu sond na klatkę. Zrzut tworzy nazwę z ID, odrzuca istniejący plik i kopiuje bufor BGRA. Sprawdzić arytmetykę rozmiaru przed mnożeniem na x86, własność bufora konwertera i błędy zapisu dla obsługiwanych rendererów. Brak dowodu błędu na typowej rozdzielczości.

Kontrola kontraktowa PowerShell. Invoke-ApiAccessibilityTests.ps1 przeszedł dla 85 par przykładów. Test-Json przyjął wszystkie sześć żądań A04 zawierających tylko kopertę. Dla odtworzonej z kodu odmowy inventory_use (ok=false, status=rejected, engine_accepted=false, result_confirmed=false) odrzucił wynik z powodu braku error_code i error. To kontrola sztucznej próbki, nie nowa odpowiedź z gry.

Wspólne bramki rozpoznano w obsłudze 33 komend z flagami katalogu. Dla trade_transfer, trade_commit i trade_cancel prowadzą przez requireActiveTrade (Lifecycle:5217–5234) do kontroli obu uprawnień, obecności gracza i aktywnego trybu. player_move wymaga dodatkowo allow_world_interactions przy drabinie i zaklęciu (Diagnostics:2942,2993), player_navigate przy otwieraniu drzwi (NavigationRuntime:692). script_trace sprawdza flagę przy starcie, test_setup udostępnia status przed sprawdzeniem uprawnień do zmiany. CodeMaster (Diagnostics:4442–4464) rozróżnia nazwy wejść, rozwiązanie obiektów po nazwie, porządek i surowy licznik. Dynamiczne powiązania skryptowe i pełna historia nie wynikają z tej odpowiedzi.

## Nawigacja i wiarygodność porównania

RoutePlanner używa kolejki wag, LocalPlanner rozwija do ośmiu sąsiadów z ograniczoną liczbą sond. Lokalna heurystyka opiera się na odległości poziomej. Koszt wyszukania zależy od grafu i liczby odrzuconych wpisów kolejki. LocalAvoidance liczy najmniejszy odstęp w czasie dla prostego kierunku i ośmiu alternatyw. Wyjątek wymaga rzeczywistego płytkiego nakładania, rosnącej separacji i końcowego marginesu 12. Dawny błąd traktowania samej poprawy jako bezpiecznej drogi nie jest widoczny. Podział na piętra pozostaje przybliżony. NavigationRuntime:476–619,627–900,1005–1318 rozdziela łączniki, drzwi, krawędzie, cele ruchome i wykrywanie utknięcia. Porównuje generację, gracza i WayNet. Budowa grafu jest porcjowana. Limit czasu ogranicza powtórki, ale nie czas pojedynczego wywołania silnika. Drabina sterowana wejściem nie dowodzi automatycznego planowania trasy przez drabinę.

- [v0.9.0](../v0.9.0/V0.9.0-NAVIGATION-VALIDATION.md). W results.jsonl serii a2-c25 jest 174/187 PASS. Dodatkowe cztery przypadki drzwi c25r dają raportowane 178. Baza to 105/147 v085 i 33/40 v085m z pomocniczym move_npc, razem 138. To porównanie wymaga opisania wariantu DLL i reguły powtórek. Raport jawnie zmienia progi przed drugą macierzą. Wyniki podstawowe 19/20 i podążanie 18/20 nie spełniały pierwotnych progów. Nie unieważnia to decyzji właściciela.
- [v0.9.5](../v0.9.5/V0.9.5-COMBAT-VALIDATION.md). A07 podaje rozliczenie 187 ID. offnet-08 nie dotarł do miejsca startu, interrupt-04 nie wywołał zdarzenia. W osobnym badaniu dziewięciu przypadków przyjęto po jednym pierwszym wyniku dla pary numer sesji i scenariusz. nr90 ma 183 rekordy, sesja 11 powtarza follow-13, follow-17 i special-08 po ERROR. Pozostawienie pierwszych daje 130 PASS, 45 FAIL i 5 ERROR. nr95 daje 134 PASS, 44 FAIL i 2 ERROR. Kod src/navigation i NavigationRuntime.ipp nie różni się między tagami. Wynik wspiera brak dużej regresji w tej próbce. Nie dowodzi równoważności. special-27 spada z 12 do 7 na 20. Nie zaliczać tej serii jako dodatkowych 360 różnych wymagań.

## Walka i sterowanie

`CombatControllerCore` określa warunki końca, `CombatTactics` reguły adaptive, `AutonomousCombat` decyzje trzeciego trybu. Integracja zachowuje tryb legacy. NavigationRuntime:901–914 i Lifecycle:1682–1697 odrzucają nakładające się działania. AutonomousCombatRuntime:741–765 rozróżnia utratę celu, śmierć, nieprzytomność, limity postępu i utratę pierwszego planu ponad 5 s. Zwykła przegrana nie oznacza awarii. Nie oceniano ponownie strategii, sprawdzono wiarygodność pomiaru.

| DLL / tryb | Podstawowe | Trudne | Średnia strata HP w podstawowych | Odrzucone |
|---|---:|---:|---:|---:|
| 6FD3889B legacy | 25/100 | 0/20 | 183.08 | 40 |
| 6FD3889B adaptive | 67/100 | 3/20 | 110.83 | 26 |
| 2D9B68A2 autonomous | 100/100 | 18/20 | 16.08 | 0 |

Ponowne zliczenie baseline.jsonl i candidate2.jsonl po valid, class i tactics dla macierzy 7C6B7482. Z 306 rekordów bazy pozostaje 240. W C2 zachowano wszystkie 120. Przy wygranych sprawdzono życie bohatera i śmierć lub nieprzytomność badanych celów. Wszystkie 120 C2 mają input_released=true i control_keys_down=0. Osobną serię przerwań rozlicza A08. Warunki wejściowe różniły się sporadycznie, w tym broń NPC i początkowe HP. Pięć prób na wariant w jednym środowisku ogranicza uogólnienie na inne światy, mody i konfiguracje. Dla dystansu i magii porównanie wyniku obejmuje także różnice doboru broni.

Po dopasowaniu combat.blow_resolved do combat_id w C2 odnotowano 224 ciosy sparowane przez gracza i 149 sparowanych przez przeciwnika. Kierunek ma znaczenie. StartParadeEffects dotyczy kontrolera atakującego, patrz AutonomousCombatRuntime:310–318 oraz API:805. Nie sumować obu stron. W 101 zdarzeniach evaded początkowo był zasięg, przy uderzeniu 89 poza zasięgiem i 12 nadal w zasięgu. To klasyfikacja oparta na manewrze oraz braku przypisanych obrażeń i parowania, bez dowodu że unik był jedyną przyczyną. Pozostało 79 unresolved. A24 wymaga ostrożności przy interpretacji kontrataków. Żaden z tych liczników nie zastępuje bilansu HP.

## Wydajność i stabilność

C2, current_or_last_fight, 151 813 odstępów QPC między wejściami RenderBlit. Średnia ważona liczbą próbek 9,111 ms, maksimum 3893,49 ms. Próg 50 ms przekroczono w 5 ze 120 walk. Suma czasu combat_controller_tick podzielona przez liczbę odstępów to 14,09 µs, a autonomous_combat_frame 37,96 µs. Maksima pojedynczych wywołań 5712,4 i 1337,9 µs. Łączna skala około 0,052 ms na odstęp zgadza się z raportem dla i5-6300U. Nie jest to pomiar całego CPU ani łącznego narzutu DLL. Unikać dodawania czasów zagnieżdżonych hooków i pracy asynchronicznej do klatki.

stability-c2.log potwierdza 70,8 min w jednym procesie i przywrócenie zapisu według narzędzia. Raport L127–131 podaje 69 walk i wczytań, pamięć prywatną od 480 MB w piątej minucie do 577 MB i około 3 dodatkowe uchwyty na wczytanie. W v0.9.0 też obserwowano +3. Brak przypisania do modułu. Wcześniejszy postój 9,95 wobec 10,08 ms na v0.8.5 miał rozrzut sesji 4%. Nie potwierdzono kosztu poniżej 2% dla każdej konfiguracji.

Bezczynne odpytywanie jest ograniczone do startu odczytu co 200 ms, pozostałe etapy pompy nadal pracują. Skan żywych VObów O(V) przebudowuje zbiór po unieważnieniu lub upływie 50 ms. Nowy uchwyt unieważnia migawkę. Wymuszone rozpoznanie, wielostronicowa diagnostyka wizualna, pełna kopia obrazu i alokacje JSON są kandydatami do pomiaru T09. Nie zmieniać czasu ważności uchwytów na podstawie samej złożoności.

## Kompilacja, dystrybucja i dokumentacja

CMake 3.24+, MSVC, wskaźnik 4 bajty, C++20, G2A. Gitlinks Gothic API `6e554b0` i Union API `167c557`. Skrypt budowania pozwala wskazać CMake, Ninja i katalog wyjściowy. Workflow dev-build testuje Linux bez silnika i Windows x86 z osobnymi procesami PowerShell. CI nie uruchamia Gothica. Archiwalne skrypty paczek są wersjonowane, Backup-DevBridgeTestState odwołuje się do Rotate-DevBridgeBackups. Nie wykonano rotacji ani odinstalowania. Powtarzalność bitowa z czystej instalacji narzędzi pozostaje niezmierzona.

Lokalny ZenGinDevBridge-0.9.5-win32.zip. 118 wpisów bez zduplikowanych nazw, 117/117 zgodnych skrótów po odczycie strumieni, manifest osobno. PE Machine 0x014C, protokół 1, 85 komend. source_revision `e10547f722aeefab57196f3694679ca92400f667`, native_source_revision `7006c2c29831394a2fce1326b15e825f9db306d3`. Brak różnic src, CMakeLists.txt i third_party pomiędzy rewizją natywną a bazą audytu. Bez ponownego pobrania ani przebudowy.

- ZIP SHA-256 `530FF0B443C12DB4972A14AE9E1C897C2C96BC128CADDD8800E969CBC2A05465`
- DLL SHA-256 `2D9B68A25F7DF890DE50505412C6C390F11FB7945CD902B3B98BDC537DC63D4F`

Paczka zawiera LICENSE projektu MIT, obie noty THIRD_PARTY_NOTICES i teksty Detours, Gothic API, Union API, libogg, libvorbis, nlohmann-json i zlib. Sprawdzono obecność plików. Nie wydawano opinii prawnej. Dokumentacja wskazuje Gothic II 2.6 (fix) i Union 1.0M. Klient podstawowy obsługuje PowerShell 5.1 lub 7 według instrukcji, narzędzia automatyzacji i przykład Python potrzebują pwsh. Nowy użytkownik może zostać skierowany do starszego pakietu przez A17, a agent może zbudować niekompletne żądanie z A04. Brak aktualnego dowodu cyklu instalacja → aktualizacja → usunięcie.

**Decyzja.** Zachować dotychczasowe mechanizmy rozgrywki jako punkt odniesienia. Naprawy rozpocząć od trwałości wyniku IPC i sprawdzania odzyskiwania. Warunki ponownej decyzji określono w planie testów. W audycie nie zmieniano kodu, ustawień ani danych gry.
