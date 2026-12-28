[🇵🇱 Polski](AUDIT-FINDINGS-V1.0.0.md) | [🇬🇧 English](AUDIT-FINDINGS-V1.0.0.en.md)

# Rejestr ustaleń przed v1.0.0

Baza 323e4777d68d2a3fb14f7d8e69a4b09b0afd20a2. P0 krytyczny, P1 poważny, P2 istotna kwestia jakości, P3 mniejsze ograniczenie, P4 opcjonalne. Pewność dotyczy opisanego mechanizmu lub luki dowodowej. Skutki w grze mogą nadal być hipotetyczne. Lokalizacje odnoszą się do polskich raportów i lokalnych dowodów według nazwy pliku. Powiązania wskazują zależne prace, nie kolejność wykonania.

## A01 · P1 · Możliwe powtórzenie przy niepewnym odczycie IPC

**prawdopodobne** · `src/Plugin.ipp:986–1028,1065–1086,1680–1749` · A11 A15

Po wykonaniu operacji przejściowy błąd odczytu pliku żądania daje ten sam false co inny identyfikator. Przed publikacją powstaje RequestMismatch, po podmianie odpowiedzi możliwy jest Published bez usunięcia żądania.

Obie gałęzie zerują requestState. Tylko PublishedRequestRemovalPending ustawia removalPendingId. Jeżeli ten sam plik nadal jest ważny przy kolejnym odczycie, możliwa jest druga mutacja. Prześledzono przepływ, bez obserwacji podwójnego skutku w grze.

Rozróżnić brak, inny ID i błąd I/O. Zachować zakończony ID i wynik do rozstrzygnięcia publikacji oraz sprzątania. Ryzyko zablokowania nowego żądania. T01 sprawdzi jeden skutek i postęp po ustąpieniu błędu.

## A02 · P1 · Przedwczesne potwierdzenie odzyskania

**potwierdzone** · `client/powershell/Invoke-DevBridgeTestSuite.ps1:115,180–245,315–320 + Query-DevBridge.ps1:74–80,157–171` · A03 A12

Restore-Baseline przekazuje identyfikatory niepotwierdzonych operacji jako potwierdzenie już przy odczycie player_state. Klient archiwizuje i usuwa znaczniki przed sprawdzeniem menu, procesu, slotu i odcisku.

Po błędzie odtworzenia ten zestaw zatrzymuje się, lecz znika trwała blokada dla następnego klienta. Potwierdzone położenie operacji na pliku, brak dowodu uszkodzenia zapisu.

Zachować trwały stan odzyskiwania. Pozwolić jego właścicielowi tylko na niezbędne odczyty i kontrolowane wczytanie. Rozliczyć dokładne ID po pełnym sprawdzeniu. Ryzyko zakleszczenia po restarcie. T02 przerywa każdy etap i sprawdza następnego klienta.

## A03 · P2 · Wynik innej operacji zapisu

**potwierdzone** · `src/Lifecycle.ipp:4827–4846,4895–4902,4959–4969` · A02

Własny operation_id nie ma automatycznego prefiksu rodzaju. Obie funkcje zwracają poprzedni rekord dla tego klucza bez porównania slotu i typu.

W okresie retencji ponownie użyty ID może zwrócić stary sukces dla innego zamiaru. Nowa operacja nie następuje. Klient sprawdzający typ i slot może wykryć sprzeczność.

Porównywać rodzaj, slot i istotne parametry z zapamiętanym zamiarem. Odrzucić konflikt. Ryzyko złamania prawidłowej idempotencji. T03 obejmuje powtórzenie i zmianę parametrów.

## A04 · P2 · Braki w wymaganych polach

**potwierdzone** · `docs/api-commands.json:combat_engage,inventory_use,inventory_equip,inventory_unequip,item_drop,trade_transfer + tools/generate-api-schemas.mjs:47–58 + src/Lifecycle.ipp:1691–1692,1741–1745,5521–5523,5570–5577,5806–5816` · A05 A19

Katalog ma puste required i brak constraints w sześciu wpisach. Generator wymaga wtedy tylko id i command.

Każdy z sześciu przykładów pomija dane operacji. combat_engage wymaga target_vob_id, lista dodatkowych celów ma limit ośmiu napisów. W poprawnym stanie gry cztery akcje przedmiotów wymagają instance_id, wymiana także side i row_index. Dokument może przejść walidację, a DLL zwrócić invalid_request.

Uzupełnić źródło katalogu i wygenerować schematy. Ryzyko odrzucenia starszych wariantów. T04 usuwa kolejno każde wymagane pole i zachowuje poprawne przykłady.

## A05 · P2 · Odmowa silnika poza schematem odpowiedzi

**potwierdzone** · `src/Lifecycle.ipp:5553–5566,5614–5617 + src/Plugin.ipp:1125–1142,1855,2156 + tools/generate-api-schemas.mjs:59–68` · A04 A12

Gdy CanUse odmawia lub ReadySpell albo UseItem zwraca zero, odpowiedź ma ok=false i status rejected. Zwykła queueResponse dopisuje metadane bez error i error_code wymaganych przez schemat.

To odrębna gałąź od wyjątku obsłużonego przez queueError. Walidator może sklasyfikować odmowę jako uszkodzony transport. Test mikstury z ok=true nie bada tej gałęzi.

Uzgodnić wariant odmowy tylko dla potwierdzonych odpowiedzi. Zachować pola starszych klientów. Ryzyko zbyt szerokiej akceptacji. T04 testuje odmowę, wyjątek i niekompletną kopertę.

## A06 · P2 · Zakres ważności uchwytów VOb

**prawdopodobne** · `src/Diagnostics.ipp:1123–1161,1216–1244 + src/Plugin.ipp:2224–2252` · A14

Identyfikator łączy generację świata i kolejny numer bez rozróżnienia procesów. Nowy proces może odtworzyć ten sam ciąg po podobnej sekwencji przydziałów.

Przy wznowieniu z pamięci klienta możliwe wskazanie innego żywego obiektu. Unieważnienie RemoveVob i reset przy wczytaniu działają wewnątrz procesu. Nie stwierdzono użycia zwolnionej pamięci.

Unieważniać pamięć klienta po zmianie procesu i generacji. Przed mutacją ponownie rozpoznać cel. Ryzyko utraty zgodności formatu ID. T05 wymusza ponowne rozpoznanie bez zmiany formatu na początek.

## A07 · P2 · Nieodtwarzalna liczba zaliczeń nawigacji

**potwierdzone** · `docs/V0.9.5-COMBAT-VALIDATION.md:136–139 + regress-c2.log:199,286–292` · A14

Raport podaje 171/187 w pierwszym przebiegu. W 188 rekordach a2-v095c2 jest 187 różnych ID. Tylko lifecycle-08 ma dwie próby, ERROR i PASS.

Pierwsze wyniki dają 169 PASS, 13 FAIL, 2 ERROR, 2 NOT RUN i 1 PARTIAL. Ostatnie dają 170 PASS. Nie odnaleziono dodatkowego zaliczenia w tej serii. Mieszanie powtórek nie wyjaśnia całej różnicy.

Wyprowadzić tabelę z identyfikatorów i kolejności, wyjaśnić brakujący wynik lub opublikować korektę. Ryzyko pomieszania zestawów. T07 weryfikuje sumy i oddziela powtórki.

## A08 · P2 · Przerwanie walki i anulowanie mają różne kryteria

**potwierdzone** · `docs/V0.9.5-COMBAT-VALIDATION.md:29 + control.ps1:36–53,62–100 + control.jsonl + regress-c2.log:109` · A07

W 45 wierszach control.jsonl test akceptuje m.in. target_dead. Parametr End nie wymusza oczekiwanej przyczyny. Dodatkowy combat_cancel ma tylko skrócony zapis.

37 cancelled, 2 target_dead i po jednym timed_out, first_hit, hit_count_reached, minimum_player_health_reached, game_state_blocked, player_dead. Wszystkie 45 mają dwa zerowe pomiary klawiszy i ping. Brak identycznych dowodów dla 46/46.

Oddzielić przyczynę końca, zwolnienie wejścia i dostępność API. Ryzyko losowego końca przed anulowaniem. T08 osobno liczy wcześniejszy koniec i faktyczne anulowanie.

## A09 · P2 · Niepotwierdzone leczenie

**wymaga weryfikacji** · `src/Lifecycle.ipp:5516–5566 + claude-api-enabled.ps1:21 + claude-api-extra.ps1:14 + regress-c2.log:106,119` · A04 A05

Po przyjęciu ITPO_HEALTH_01 pozostało 1000 HP i jedna sztuka. Drugi test stwierdza brak zużycia mikstury, lecz zalicza grupę dzięki żywności.

Test ustawia 1000 i oczekuje więcej, bez warunku HPmax > HP i asercji zmiany zapasu w pierwszej próbie. Przyczyna w grze nierozstrzygnięta. Akceptacja UseItem nie potwierdza leczenia.

T06 porówna naturalne użycie i API w identycznym stanie. Naprawiać ścieżkę dopiero po odtworzeniu różnicy. Ryzyko sztucznego leczenia lub podwójnego użycia.

## A10 · P2 · Brak dowodu zamknięcia transakcji

**potwierdzone** · `src/Lifecycle.ipp:5793–5851,6085–6121 + tests/Invoke-TradeRuntimeTests.ps1:21–36 + regress-c2.log:110,120` · A04

Nie osiągnięto aktywnej wymiany. Druga próba otworzyła rozmowę bez opcji handlu. Obie NOT RUN.

Warunki rozmowy nie gwarantują wejścia w handel. Kontrole uczestników i wiersza w kodzie nie dowodzą zwrotu przedmiotów. Brak dowodu utraty przedmiotów.

T06 wymaga sprawdzonego zapisu z aktywnym kupcem i bilansu obu stron. Ryzyko nieodwracalnego zatwierdzenia, stosować tylko jednorazowy stan testowy.

## A11 · P2 · Niestabilność atrapy IPC

**potwierdzone** · `tests/Invoke-ClientRecoveryTests.ps1:48–57` · A01 A02

Receive-Request sprawdza istnienie i czyta raz. Obecność ścieżki nie gwarantuje uzyskania współdzielonego dostępu.

Dwa lokalne przebiegi PowerShell 7 przerwane błędem ReadAllText dla zajętego request.json na różnych etapach. To ERROR testu, brak podstaw do przypisania DLL. Proces trzymający plik nieustalony.

T01 ograniczy oczekiwanie atrapy na odczyt do terminu i policzy wykonania. Nie ponawiać wysłania. Ryzyko zamaskowania trwałego błędu, wymagać osobnej próby stałej blokady.

## A12 · P2 · Niedostateczne potwierdzenie koperty odpowiedzi

**potwierdzone** · `client/powershell/Query-DevBridge.ps1:157–166,201–236` · A02 A05

Dopasowanie ID wystarcza do obsługi odpowiedzi. Dla późnej odpowiedzi ten sam warunek rozlicza znacznik bez sprawdzenia command, wersji i logicznego ok.

Przy niekompletnym, ale parsowalnym rekordzie klient może potraktować nieznany wynik jako rozstrzygnięty. Ryzyko potwierdzono w logice, bez udokumentowanej szkody.

T02 wymaga walidacji wspólnych pól i zgodności z właścicielem przed rozliczeniem w każdej ścieżce. Ryzyko odrzucenia starszej legalnej odmowy, uwzględnić A05.

## A13 · P3 · Nazwa slotu zmieniana przed ostatnią kontrolą

**potwierdzone** · `src/Lifecycle.ipp:4921–4939` · A03

m_Name otrzymuje nowy tekst przed checkRequestControl. Brak przywrócenia nazwy, jeśli kontrola rzuci wyjątek.

Gdy upłynie termin między walidacjami, może pozostać zmiana metadanych w pamięci. Brak dowodu zapisu na dysk.

T03 przygotować tekst lokalnie i ograniczyć czas zmiany do faktycznego zapisu. Sprawdzić nazwę po przerwaniu. Ryzyko przywrócenia starej nazwy po prawidłowym zapisie.

## A14 · P3 · Znaczenie follow_completed

**potwierdzone** · `src/NavigationRuntime.ipp:1005–1045` · A06 A07

Upływ czasu kończy podążanie przed kolejnym sprawdzeniem celu co 500 ms. Warunek nie wymaga dystansu końcowego.

Interpretacja sukcesu czasowego jako dotarcia daje fałszywy wynik testu, szczególnie gdy NPC znika na końcu. Nie wykazano błędu samego sterowania.

Opisać semantykę i mierzyć czas w paśmie odległości oraz obecność celu w T07. Ryzyko zmiany zgodnego zachowania, pozostawić status protokołu.

## A15 · P3 · Jednorazowy heartbeat może nie powstać

**potwierdzone** · `src/Plugin.ipp:1619–1676` · A01

written ustawiane po zakolejkowaniu, niezależnie od późniejszego sukcesu zapisu. Worker aktualizuje tylko pomiar.

Chwilowy błąd zapisu lub podmiany pliku może pozostawić nieaktualny sygnał do restartu mimo działającego ping.

T01 rozdzielić wysłanie od potwierdzenia, ograniczyć ponowienia. Ryzyko zalewu kolejki, wymagać jednej aktywnej pracy.

## A16 · P2 · Opóźnienia i przyrost uchwytów bez atrybucji

**wymaga weryfikacji** · `src/Plugin.ipp:1738–1746,2224–2252 + docs/V0.9.5-COMBAT-VALIDATION.md:120–131 + docs/V0.9.0-NAVIGATION-VALIDATION.md:93–112` · A01 A08

W raportach występują długa klatka 3,9 s i około trzy dodatkowe uchwyty na wczytanie. Ponowienie usuwania pliku używa wywołania synchronicznego w pętli gry.

Pierwsze parowanie i wielokrotne wczytywanie to różne warunki. Brak dowodu związku z ponowieniem usuwania, wycieku w DLL lub winy nośnika. Możliwe długie przestoje.

T09 rozdzieli czas wywołania silnika, wątku gry i I/O oraz typy uchwytów. Zmieniać tylko przypisany koszt. Ryzyko naruszenia kolejności IPC.

## A17 · P2 · Sprzeczne instrukcje wersji stabilnej

**potwierdzone** · `README.md:5,21,86,115,165 + README.en.md:5,19,84,113,163` · A18

Nagłówek kieruje do 0.9.5, szybki start i polecenie pobrania kodu do 0.9.0. Sekcja statusu nadal nazywa 0.9.0 aktualną.

Nowy użytkownik może pobrać wersję bez autonomous. Tag i archiwum poprzedzają korektę dokumentacji na main.

T10 kontrolować aktualne odsyłacze i przykład checkout w obu językach przed pakowaniem. Ryzyko nadpisania historii, pozostawić archiwalne odsyłacze.

## A18 · P3 · Pochodzenie DLL i domyślne wersje

**potwierdzone** · `tools/Package-Navigation.ps1:8–14,23–32,61–85` · A17

Skrypt sprawdza przodka, dostarczony hash i architekturę. Domyślna wersja to 0.9.0, baza to paczka 0.8.5. Pokrewieństwo w Git nie wiąże pliku z kompilacją.

Przy zmianie źródeł między rewizjami można pomylić artefakty. W badanym ZIP nie wykryto rozbieżności sum.

T10 wiązać manifest z wynikiem budowania i sprawdzać różnice wejść. Ryzyko odrzucenia legalnej zmiany dokumentacji, oddzielić wejścia natywne.

## A19 · P4 · Ograniczenia ekstrakcji statycznej

**potwierdzone** · `tools/native-contract.mjs:4–15,75–113 + tools/check-api-contract.mjs:38–65` · A04 A05

Wyrażenia regularne zbierają pierwszą definicję nazwy z siedmiu plików. Brakuje AutonomousCombatRuntime.ipp. Lista required jest sprawdzana strukturalnie.

Rozgałęzienia i przeciążenia mogą umknąć kontroli. Zielony test nie wykrył A04 ani A05.

T04 dodać przykłady negatywne i jawny wykaz obsługiwanych wejść. Ryzyko sprzężenia z formatowaniem, preferować testy zachowania.

## A20 · P2 · Skan rozłożony na klatki a generacja

**wymaga weryfikacji** · `src/Plugin.ipp:698–714,1254–1274,1372–1390,2224–2244` · A06 A14

PendingScan przechowuje adres świata. Kontrola porównuje wskaźnik, podczas gdy hook wczytania jawnie rozpoznaje ponowne użycie adresów.

Jeśli zewnętrzne wczytanie pomiędzy partiami nie pokaże pustego ani innego świata, wynik może połączyć pomiary dwóch stanów. Nie odtworzono, klient szeregowy ogranicza to okno.

T05 sprawdzi zmianę samej generacji. W razie potwierdzenia przerwać skan przed publikacją. Ryzyko odrzucenia próby przy podwójnym powiadomieniu.

## A21 · P2 · Częściowa zmiana przed wpisem do rejestru

**prawdopodobne** · `src/Lifecycle.ipp:6284–6320,6694–6711,6762–6775` · A09 A02

remove_item sprawdza dostępność z góry, ale usuwa stosy kolejno. Wpis undo powstaje po sprawdzeniu całej ilości.

Jeśli silnik zmieni pierwszy stos i odmówi następnej operacji, wyjątek wyprzedzi wpis do rejestru. Samo restore nie dowodzi powrotu do bazy. Nie stwierdzono takiego zdarzenia w grze.

T06 zasymulować odmowę drugiego usunięcia. Zachować ślad częściowej zmiany i wymagać sprawdzonego odtworzenia. Ryzyko duplikacji przedmiotów przy ślepym cofnięciu.

## A22 · P2 · Budżet iteracji nie ogranicza całej klatki

**potwierdzone** · `src/VisualDiagnostics.ipp:333–360 + src/Diagnostics.ipp:1172–1218,3242–3286` · A16

Pomiar budget_ms rusza po SearchVobListByBaseClass. Ograniczenia liczby wyników i kursora nie dzielą samego zebrania listy.

Duża scena i kolejne strony mogą powtarzać pracę liniową. Zrzut obrazu oddzielnie kopiuje bufor i zapisuje plik synchronicznie. Nie przypisano im konkretnych zawieszeń.

T09 zmierzyć osobno enumerację, filtrowanie i zapis. Uściślić zakres budżetu. Ryzyko nieaktualnych obiektów po zbyt długim buforowaniu.

## A23 · P2 · Utrata poprzednich flag kamery

**wymaga weryfikacji** · `src/Plugin.ipp:1340–1368,2104–2138,2270–2281` · A06 A20

camera_set zeruje translate i rotate. Przy niezgodności kamery w hooku wywoływane jest releaseCameraOverride(false), które usuwa też zapamiętane flagi.

Jeśli w obrębie tego samego świata zmieni się kamera lub jej VOb, a AI pozostanie to samo, może ono nadal mieć zera. Trwałość AI w tym przypadku wymaga pomiaru.

T05 porównać obie flagi na żywej instancji po zmianie i po wczytaniu. Przywracać tylko przy potwierdzonej tożsamości. Ryzyko ingerencji w nową kamerę.

## A24 · P2 · Licznik kontrataków a rzeczywista utrata HP

**potwierdzone** · `src/Diagnostics.ipp:1039–1056 + src/AutonomousCombatRuntime.ipp:281–306,684 + docs/V0.9.5-COMBAT-VALIDATION.md:86–89` · A08

Hook przekazuje również loss równe zero. targetHits sprawdza dodatnią stratę, lecz counterHits sprawdza czas po obronie tego przeciwnika poza warunkiem loss > 0.

W ciągu 1500 ms zerowa strata może zwiększyć licznik i skasować okno. W próbkach istnieją zdarzenia zerowe, nie wykazano zawyżenia konkretnego wyniku. Nie podważa to pomiaru zwycięstw.

T08 sprawdzić zerową i dodatnią stratę dla tego samego i innego przeciwnika. Powiązać licznik obrażeń z dodatnią stratą bez zmiany sterowania. Ryzyko zmiany historycznej interpretacji metryki.
