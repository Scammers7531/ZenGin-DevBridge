[🇵🇱 Polski](TESTBED-STATUS.md) | [🇬🇧 English](TESTBED-STATUS.en.md)

# Odizolowane środowisko testowe

## Lokalny kandydat v0.4.0 — build 019F6C38 (nieopublikowany)

Kandydat DLL Windows x86 ma SHA-256 `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`. Został zbudowany po poprawkach odczytu nieaktywnego stanu handlu oraz raportowania nieznanego trybu broni; po tej kompilacji DLL nie była ponownie budowana.

### Testy automatyczne i diagnostyczne

- Test mock routingu i klienta zaakceptował wszystkie 75 nazw komend, ich dispatch, pola payloadu i typy JSON. Przeszły też testy blokady klienta, obserwatora sesji, porównywania snapshotów i walidacji sekwencji; siedem kontroli zgodności klienta i dziesięć kontroli smoke runtime zakończyło się pomyślnie.
- Sekwencja `diagnostic-smoke.json` przeszła w uruchomionym Gothicu: 7/7 odczytów, w tym `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search` i `trade_state` poza handlem. Nie przeprowadzano pełnych testów semantycznych wszystkich 75 komend w silniku.
- `combat_state` zwróciło `null` dla nieznanego trybu broni, a nie mylące `false`. `trade_state` poza aktywną rozmową handlową nie odczytywało nieaktywnego, niezainicjalizowanego stanu. W buforze zdarzeń zarejestrowano rzeczywiste obrażenia gracza.

### Nieudane próby sterowania i ograniczenia

- `combat_engage` na owcy z 10 HP zakończyło się `no_progress`, z `attack_attempts:0` i `confirmed_player_hits:0`; bohater nie miał wyposażonej broni. Nie potwierdzono trafienia, bloku, uniku ani pokonania celu.
- Pomocnik trasy przeszedł test planowania i odrzucenia wykonania bez jawnego zezwolenia. Próba wykonania w testbedzie nie dotarła do pierwszego waypointu: odcinek zakończył się `movement_stalled`, mimo że postać przemieściła się o 1308,903 jednostki. W pobliżu znajdował się wrogi `YGOBBO_GREEN`; log zdarzeń zarejestrował osiem trafień po 5 HP i śmierć gracza. To nie jest udany test przechodniości. Nie powtarzano próby w tym wrogim miejscu.
- Próba nie zapisała gry; manifest 54 plików zapisów zachował rozmiary i sumy SHA-256. Sesja gry została zamknięta. Ruch trasą pozostaje niepotwierdzony na tym buildzie, nie ma automatycznego omijania przeszkód, a sterowanie boczne jest eksperymentalne.
- Nie zmierzono wydajności finalnej DLL. Nie wykonano runtime testów udanego handlu, walki, wyposażania ani upuszczania przedmiotów. Kandydat pozostaje lokalny i nie jest opublikowany.
- Test instalacji z paczki: DLL i klienta PowerShell wypakowano wyłącznie z ZIP-a v0.4.0; suma zainstalowanej biblioteki odpowiada `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`. Klient z ZIP-a zgłosił `ping` v0.4.0/protokół 1, odczytał listę menu i slotów, a następnie wczytał istniejący `DevBridge-Control-Test` (`savegame1`) przez `Spiel laden`. Nie rozpoczęto nowej gry ani nie zapisano stanu.
- Po wczytaniu odczyty z klienta ZIP potwierdziły `NEWWORLD`, aktywną rozgrywkę, bohatera 40/40 HP bez dialogu i blokad sterowania, 10 wyników `npc_search`, 130 obiektów `trigger_search`, nieaktywny `trade_state` z polami nieaktywnymi ustawionymi na `null` oraz `weapon_drawn_estimate:null` przy nieznanym trybie broni.
- Po zamknięciu testu przywrócono testbedową DLL (`3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`) i konfigurację (`A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C`). Końcowa kontrola wykazała 0 aktywnych procesów testbedu i 0 różnic w 54 plikach manifestu zapisów.

## Weryfikacja wydania v0.3.0 — finalna DLL 8B7D9904

Finalna DLL Windows x86 ma SHA-256 `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. W Gothicu 2.6 (fix) z Union 1.0M potwierdzono jej załadowanie z `System/Autorun` w izolowanym testbedzie; `ping` zgłosił wersję `0.3.0` i protokół `1`. Nie wykonano porównywalnego pomiaru wydajności dla tej kompilacji.

### Wczytanie i dojście do punktu testowego

- W izolowanym testbedzie uruchomiono profil `GothicGame.ini` i z menu `Spiel laden` wczytano przygotowany zapis kontrolny przez API; operacja `save_load` zakończyła się statusem `completed` dla świata `NEWWORLD`. Nie uruchomiono nowej gry ani nie nadpisano istniejącego zapisu.
- Trasę ruchu złożoną z 22 odcinków WayNetu (8897,69 jednostki, każdy segment `target_reached` i `input_released:true`) sprawdzono na wcześniejszej DLL 0A74. Nie powtarzano jej na finalnej DLL 8B7D9904 i nie należy traktować tego jako wyniku ruchu dla finalnego pliku.
- `npc_search` znalazło Xardasa (`NONE_100_XARDAS`) w zasięgu testowego bohatera. Interakcję rozpoczęto z normalnej odległości; przygotowany zapis kontrolny pozostał niezmieniony.

### Rzeczywista rozmowa z NPC

- `npc_interact` rzeczywiście rozpoczęło rozmowę z Xardasem przez standardowe wejście `GAME_ACTION` przetworzone przez `oCAIHuman::DoAI`. `dialogue.interaction_confirmed` potwierdziło jedną klatkę AI i `input_released:true`; `dialogue.started` potwierdziło aktywną sesję `d1`. Nie wywoływano funkcji skryptowych ani nie omijano warunków fabularnych.
- `dialogue_choices` odczytało bieżące wybory widoku silnika. Wybrano dwie odpowiedzi, a tekst wypowiedzi Xardasa odczytano z `game_conversation_view`. Nieistniejący identyfikator oraz identyfikator z poprzedniego widoku zostały odrzucone jako `stale_dialogue_choice`.
- `dialogue_history` zarejestrowało rozpoczęcie, wybory, wypowiedzi i zakończenie sesji. Wybrane odpowiedzi gracza nie zostały ponownie zarejestrowane jako wypowiedzi NPC. Wybór `ENDE` zakończył sesję; `dialogue_state` potwierdziło `active:false`, a `game_state` zwróciło puste `control_blockers` i dostępne zwykłe sterowanie.

### Rzeczywista interakcja z obiektem

- `vob_interact` zadziałało na łóżku (`w2-v126`, wizual `BEDHIGH_NW_NORMAL_01.ASC`). Wydarzenie `world.vob_interaction_confirmed` wykazało zmianę stanu ciała bohatera z 0 do 12 oraz jego powiązanie z obiektem (`npcsCurrent` 0→1, `player_bound_to_mob:true`). Liczbowy stan łóżka pozostał 0; plugin nie wymuszał stanu obiektu.
- Plugin ustawił cel i podał `GAME_ACTION` na jedną klatkę przez normalny hook AI gracza, a następnie zwolnił wejście. To odtwarza ścieżkę używaną przez zwykłą akcję gracza w silniku; w tej sesji nie wykonano osobnej ręcznej próby klawiaturą przy tym samym łóżku.
- Łóżko wyświetliło wybór pory snu. Obecna diagnostyka przekazała go przez API dialogów jako widok związany z `PC_HERO`; wybór `ENDE` zamknął widok. `game_state` potwierdziło odzyskanie zwykłego sterowania. To znane ograniczenie klasyfikacji widoków, nie potwierdzenie rozmowy z NPC.
- Wcześniejsza próba na szafce otrzymała `interaction_unavailable`, ponieważ `CanInteractWith` odmówiło jej w ówczesnym stanie. Nie był to dowód, że każda interakcja VObem jest niedostępna; udana próba z łóżkiem potwierdza normalną obsługę obiektu.

### Regresja i ograniczenia

- Końcowy test protokołu użył klienta z finalnego ZIP-a i testowego routingu ze źródeł: wszystkie 31 wcześniejszych i 26 nowych nazw komend przeszły razem z kontrolą payloadu, typów JSON, potwierdzenia slotu, terminu, anulowania i kolejnego `ping`. Siedem kontroli zgodności przeszło z klientem dołączonym do ZIP-a. Nie jest to semantyczne wykonanie wszystkich 57 komend w grze.
- Paczkę rozpakowano do testbedu i zainstalowano z niej DLL oraz klienta; sumy DLL były identyczne. W tej instalacji sprawdzono `ping`, menu główne i wczytywania, listę slotów, wczytanie własnego zapisu kontrolnego, utworzenie i odczyt nowego zapisu w pustym slocie oraz rzeczywisty dialog z Xardasem zakończony przywróceniem sterowania. Istniejące zapisy nie zostały zmienione.
- Wcześniejsze archiwum zawierało 29 plików, a pośrednie 24: w pośrednim brakowało sześciu skryptów, z których `New-DevBridgeStateSnapshot.ps1` i `Compare-DevBridgeSnapshots.ps1` są opisane w API; dodano w nim `RELEASE-NOTES.md`. Paczka dystrybucyjna v0.3.0 ma 29 plików, zawiera siedem narzędzi testowych opisanych lub przydatnych dla użytkownika testbedu oraz wszystkie siedem tekstów licencji. `Invoke-MockProtocolTests.ps1` nie jest dołączony, bo wymaga kodu `src/*.ipp`; dokumentacja wyjaśnia, że ten test uruchamia się z pełnego checkoutu.
- Utworzono zapis kontrolny audytu w pustym slocie należącym do testów; pozostaje lokalnie w testbedzie. Nie należy do ZIP-a ani repozytorium.
- Ruch boczny pluginem pozostaje eksperymentalny. Nie ma pomiaru wydajności przypisanego DLL 8B7D9904; próbki z DLL 0A74 poniżej są historyczne.

### Przywrócenie testbedu

Po nieskutecznej próbie normalnego zamknięcia Gothica odczekano sześć sekund, sprawdzono PID i pełną ścieżkę, po czym zamknięto wyłącznie procesy Gothica i GothicStarter uruchomione z testbedu; końcowa kontrola nie wykazała aktywnego procesu testbedu. Przywrócono domyślną konfigurację (SHA-256 `A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C`) oraz bazową DLL `System/Autorun` (SHA-256 `3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`). Przywrócono też katalog `saves/current`. Wszystkie 48 plików z manifestu w `current` i slotach `savegame1`–`savegame7` są zgodne z SHA-256 sprzed testu. Własny zapis kontrolny audytu pozostaje lokalnie w testbedzie; pliki gry, zapisy i logi nie są częścią repozytorium ani paczki.

Data weryfikacji: 2026-12-01
## Historyczny etap rozwoju v0.3.0 — build 0A74

DLL wcześniejszego etapu kandydata zgłasza wersję `0.3.0` i protokół `1`; SHA-256: `0A74B8CFEA964E71D9DE3BFE4293B21CAAA03DED559AA3FFA2BC9AA2A5EE1A82`. Wyniki poniżej dotyczą wcześniejszego etapu rozwoju. Pliki gry, zapisy i testy runtime pozostają w izolowanym środowisku testowym.

### Wyniki API, klienta i testów w grze

- Test protokołu i klienta przeszedł dla wszystkich 31 dotychczasowych i 26 nowych nazw komend, zachowania typów JSON, terminów żądań, anulowania oraz kolejnego `ping`.
- W tej DLL potwierdzono `ping` v0.3.0/protokół 1, niemieckie menu i stabilne przejście `MENUITEM_MAIN_SAVEGAME_LOAD` → `MENU_SAVEGAME_LOAD`. Lista pokazała slot 1 jako zapis kontrolny; `save_load` potwierdziło wczytanie `NEWWORLD`, żywego bohatera (40/40 HP), brak dialogu i brak blokad sterowania. Nie wybrano nowej gry ani nie zapisano gry.
- `menu_back` w `MENU_SAVEGAME_LOAD` zwróciło `engine_handled:true`; kolejny `menu_state` potwierdził przejście do `MENU_MAIN`.
- Hook ruchu działał w tej DLL: bohater przeszedł rzeczywistym wejściem po 22 kolejnych węzłach WayNetu, od `NW_XARDAS_TOWER_03` do `NW_XARDAS_TOWER_IN1_28`. Każde żądanie zakończyło się `target_reached` i `input_released:true`; odcinki miały od 91 do 1492 jednostek rzeczywistego ruchu. Potwierdza to tę trasę i sam hook, nie dowolną przechodniość świata.
- `vob_search` przeszukało 23 693 węzły; pełna odpowiedź nie była ograniczona czasem ani ucięta. `monitor` zebrał 24 próbki w 5,956 s, zakończył się przez `sample_limit` i nie wykrył zastoju.
- `npc_interact` dla Xardasa w odległości 191,8 jednostki zwróciło `submitted`, `result_confirmed:false`. Po wysłaniu `EV_ASK` do kolejki NPC dialog nadal był nieaktywny, lista wyborów była pusta, a AI NPC pozostawało w `ZS_READ_BOOKSTAND`; sam łącznik `talkOther` nie stanowi potwierdzenia rozmowy.
- Wczytano osobny, agentowy zapis `savegame5` i znaleziono `ITPL_MUSHROOM_01` (`vob_id=w2-v14`). `player_walk_to` przeszedł od `[31540.902, 4563.521, -19188.496]` do `[31305.279, 4555.894, -19148.766]`: `distance_moved=239.071`, 28 klatek AI, 941 ms, `reason=target_reached`, `input_released=true`. `item_pickup` zwróciło `submitted`, a późniejszy `inventory_list` potwierdził `Dunkelpilz` (`amount:1`).
- `inventory_use` z samym `instance_id=7019` zwróciło `engine_accepted:true`; następny `inventory_list` potwierdził pusty ekwipunek. Żądanie z `name_id=ITPL_MUSHROOM_01` odrzucono, ponieważ odczyt przedmiotu zwracał pusty `name_id`. `journal_read` zwrócił jeden aktywny wpis zadania. Nie zapisano zmienionego stanu.
- W tym zapisie `npc_search` znalazło 11 NPC: najbliższe po bohaterze były zwierzęta i wrogie stworzenia, a Xardas znajdował się 4452 jednostki dalej. Nie było w pobliżu NPC z dostępną rozmową; dialogu nie wymuszano. Testowany `vob_interact` na pobliskim meblu zwrócił `interaction_unavailable` — silnik odrzucił `CanInteractWith`.
- Na finalnej DLL 0A74 utworzono własny zapis testowy w pustym `savegame6` (test kontrolny zapisu). Po zapisaniu bohater przeszedł 261,793 jednostki (`player_move forward`, 61 klatek AI, 1010 ms, `input_released:true`). Następnie zapis wczytano przez menu główne i porównano snapshot sprzed zapisu z odczytem po wczytaniu: `matched`, 125 zgodności, 0 różnic, 0 niedostępnych pól i 12 spełnionych oczekiwań. Porównanie pomijało pola dynamiczne, takie jak pozycje NPC i prędkość. Potwierdzono przywrócenie świata `NEWWORLD`, pozycji bohatera w tolerancji 1 jednostki, HP 40/40, pustego ekwipunku, jednego wpisu dziennika, podparcia kolizji oraz braku aktywnego dialogu. Zapis użytkownika w `savegame1` nie był zmieniany.

### Ograniczenia i pomiar

- Rozmowa z NPC nie została uruchomiona: w próbie z Xardasem `talkOther` nie przełożyło się na aktywny dialog, a osobny zapis nie zawierał w pobliżu dostępnego rozmówcy. `vob_interact` zależy od decyzji silnika i w przetestowanym przypadku zostało odrzucone. Ruch boczny pluginem nie ma potwierdzenia runtime na DLL 0A74.
- Screenshot sprawdzono w poprzedniej iteracji, w której ta ścieżka kodu była identyczna. W menu głównym wykonano jedną parę próbek po 30 s rozgrzewki: bez DLL proces Gothica zużył 2,203 s CPU w 30,005 s (7,34% jednego logicznego rdzenia), a z DLL 0A74 — 2,375 s w 30,002 s (7,92%). Przyrost wyniósł 0,172 s CPU na 30 s, czyli 0,58 punktu procentowego jednego rdzenia. Private bytes zmieniły się odpowiednio z 218 611 712 do 218 456 064 oraz z 224 100 352 do 223 866 880; końcowa wartość z DLL była większa o 5 410 816 bajtów. To pojedynczy pomiar całego procesu gry w menu, nie izoluje kosztu pluginu i nie mierzy aktywnego monitorowania. Pierwsza, nierozgrzana para została odrzucona, bo inicjalizacja gry nadal zmieniała pamięć. Wcześniejsze pomiary F087 pozostają historyczne.

### Przywrócenie testbedu

Po weryfikacji zamknięto uruchomiony na potrzeby testu proces Gothica; końcowa kontrola nie wykazała procesów Gothica ani GothicStarter z testbedu. Przywrócono domyślny plik konfiguracji oraz bazową DLL testbedu v0.2.0 (SHA-256 `B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4`). Wszystkie 30 plików w zapisach `savegame1`–`savegame5` zachowało pierwotne rozmiary i sumy SHA-256. Agentowy zapis testowy w `savegame6` celowo pozostał lokalnie. Żaden plik testbedu nie należy do repozytorium ani paczki.

Data weryfikacji: 2026-12-01

## Weryfikacja wydania v0.2.0 (2026-11-27)

Gothic II 2.6 (fix), x86, Union 1.0M, protokół 1. Finalna DLL Windows x86: SHA-256 `B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4`.

- 11/11 kontroli runtime i 7/7 kontroli zgodności wstecznej na finalnej DLL.
- Potwierdzono ruch do przodu (178,11 jednostki / 713 ms), dojście do dwóch celów i zatrzymanie na stromym stoku; anulowanie oraz limit czasu zwalniały wejście. Nie potwierdzono ruchu bocznego przez plugin mimo działającego ręcznego sterowania.
- Odczytano globalne symbole int, float, string i tablice; zmienne klasowe jako kolejka/status zostały odrzucone. Potwierdzono obrót, teleport, odczyt movera, próbkowanie NPC/movera i obraz TGA 800×600×32. Nie potwierdzono niepustej hierarchii VObów ani zmiany pozycji poruszającego się movera.
- Test ruchu wymaga sterowalnego świata poza dialogami. `dialogue.active` może nie wykryć widocznego dialogu. Przyczyna dodatkowego przesunięcia 74,646 jednostki między odczytami nie została rozstrzygnięta.
- Nie testowano zmiany świata podczas aktywnego ruchu ani konfliktów z innymi pluginami. Brak porównywalnego benchmarku finalnej DLL; dane pomiarowe wcześniejszej kompilacji opisano w [dzienniku zmian](../CHANGELOG.md).
- Testbed i zapisy pozostają lokalne; po testach przywrócono konfigurację i zamknięto procesy testowe.

Zobacz [publiczne wydanie v0.2.0](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.2.0).

## Wyniki historyczne (v0.1.1 i v0.1.0)

## Weryfikacja kandydata 0.1.1

Test wykonano w rzeczywiście uruchomionym Gothic II 2.6 (fix) z Union 1.0M. DLL skopiowano wyłącznie do katalogu `System/Autorun` testbedu; poprzednią bibliotekę zachowano w lokalnej kopii zapasowej. Plugin zgłosił `plugin_version: 0.1.1`, `protocol_version: 1` i `world_ready: true`.

Testy regresji zakończyły się powodzeniem dla `ping`, `vob` na `PC_HERO`, `raycast`, `camera_get`, `camera_restore` bez aktywnego nadpisania oraz `surface_grid` z siatką 3×3 (9 wyników). Przywrócono domyślną konfigurację testbedu, w której `allow_camera_control` i `allow_scenario_start` pozostają wyłączone.

Weryfikacja symboli Daedalusa użyła istniejących symboli gry oraz jednego testowego symbolu dodanego wyłącznie w testbedzie. Skalarna stała całkowitoliczbowa `TRUE` została poprawnie odczytana przez `scenario_status` (wartość 1). Użycie `TRUE` jako kolejki zakończyło się `configured_symbol_not_writable`. Symbol instancji `PC_HERO` został odrzucony zarówno dla statusu, jak i kolejki kodem `configured_symbol_type_mismatch`, przed odczytem lub zapisem wartości. Testowy symbol żądania zwrócił początkowo 0, po `scenario_start` przyjął wartość 123, a `scenario_status` potwierdził ten zapis. Jednowierszowy fixture Daedalusa pozostaje wyłącznie w izolowanym testbedzie; nie jest częścią repozytorium ani paczki wydania.

SHA-256 przetestowanej DLL Windows x86:

`C4E8213AE394352550FF31709A83E6FEA8FC6118CCDA7435554BE47AB552644A`

## Zakres lokalny

Kopia uruchomieniowa Gothic II jest wykluczona z repozytorium regułą `/build/` w katalogu głównym. Pliki gry pozostają lokalnie i nie są częścią publicznych źródeł ani paczki wydania.

## Zweryfikowane wersje

- Gothic II: 2.6 (fix)
- Union: 1.0M
- ZenGin DevBridge: 0.1.0
- Protokół DevBridge: 1

SHA-256 skompilowanego pluginu:

`DF60FBF41E927CFFC3F791B50979D64C5743DFD3E9D789FE16BD54EDE3CB9E3A`

## Testy działania

Uruchomienie bazowe bez DevBridge oraz uruchomienie z pluginem dotarły do sceny początkowej Xardasa; muzyka i dźwięk działały. Po załadowaniu DevBridge z `System/Autorun` plugin zgłosił `world_ready: true`.

Polecenie `ping` klienta PowerShell zwróciło `ok: true`, wersję protokołu 1 i wersję pluginu 0.1.0. Testy działania przeszły dla `ping`, `vob` na `PC_HERO`, `raycast`, `raycast_batch` z dwiema próbkami oraz pełnego `surface_grid` ze 121 próbkami. Sprawdzone próbki siatki zwróciły poprawne wyniki i dane materiału podłoża świata.

Przy domyślnej konfiguracji lokalnej `camera_set` i `scenario_start` zwróciły `capability_disabled`, a `camera_get` zadziałało. `camera_restore` bez aktywnego nadpisania zakończyło się bezpiecznie i bez awarii. W osobnym teście wyłącznie w testbedzie, po jawnym włączeniu sterowania kamerą, `camera_set` ustawiło nadpisanie, a `camera_restore` przywróciło zapisaną transformację i flagi AI kamery w tym samym świecie. Następnie konfigurację testbedu ponownie ustawiono tak, by obie funkcje zmieniające stan były wyłączone.

Test symulowanego protokołu przeszedł dla obsługi wersji i terminu żądania, zgodności identyfikatorów odpowiedzi, anulowania po przekroczeniu limitu czasu i potwierdzenia anulowania. Podczas tych testów uruchomienia i komend nie wystąpiła awaria. Zmianę świata w trakcie aktywnej operacji sprawdzono w kodzie, ale nie wymuszano jej w teście działania; nie jest to test długotrwałej stabilności.

## Krótki pomiar bezczynności

W tej samej scenie początkowej wykonano dwie próbki trwające 15,02 s: bez DLL DevBridge i z załadowanym pluginem. Czas CPU procesu wyniósł 15,234 s bez pluginu (101,43% jednego procesora logicznego) oraz 15,188 s z pluginem (101,08%). Różnica 0,35 punktu procentowego mieści się w szumie krótkiego pomiaru. W tym teście nie zmierzono dodatkowego obciążenia CPU w stanie bezczynności. Pomiar nie obejmuje kosztu aktywnych skanów, innych scen ani długotrwałego działania.

Lokalna kopia uruchomieniowa zajmowała 2 840 313 904 bajty (2,840314 GB / 2,645248 GiB) podczas ostatniego pomiaru. To rozmiar lokalny i może się zmienić wraz ze zmianami instalacji gry.

Podczas weryfikacji nie zmieniano żadnej instalacji użytkowej ani produkcyjnej i nie wdrażano do nich kompilacji.
