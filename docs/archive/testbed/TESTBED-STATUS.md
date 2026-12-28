[🇵🇱 Polski](TESTBED-STATUS.md) | [🇬🇧 English](TESTBED-STATUS.en.md)

## Walidacja kandydata v0.4.5 — 2026-12-16

Wszystkie poniższe próby dotyczą DLL x86 Release SHA-256 `FC889DF90B0ADA0A8315AD0110D08CB48B45D33A9062273396E742A68535CD1D`. Przeciwników przywołano w izolowanym testbedzie z oryginalnymi statystykami i bez flagi nieśmiertelności. Pozycję przygotowano przez WayNet. To kontrolowane próby, bez pełnego naturalnego podejścia.

- Dwóch bandytów `BDT_1013_BANDIT_L` (poziom 3, 40 HP, taktyka 2) pokonano w obu próbach po 20,44 i 23,66 s. Sterowanie zwolniono.
- W grupie trzech takich bandytów limit 25 s przerwał dwie próby po pokonaniu dwóch przeciwników. Przy limicie 45 s obie próby zakończyły się pokonaniem trzech po 27,23 i 29,58 s oraz zwolnieniem sterowania.
- Silny `BDT_1006_BANDIT_H` miał poziom 30, 400 HP, siłę 125 i taktykę 3. Bohater z 40 HP przegrał dwie krótkie próby. Z 300 HP i siłą 60 jedna próba zakończyła się `no_progress` bez trafienia, a druga zwycięstwem po 15,20 s. Dwie kolejne próby nie rozpoczęły walki z powodu `game_state_blocked`. Wyniki nie potwierdzają niezawodności wobec silnego NPC.
- W zapisanych decyzjach nie odnotowano `weapon_not_ready`. W ukończonych walkach odnotowano zgłoszenie dobycia i zwolnienie sterowania. Brak wpisu nie wyklucza krótkiego stanu pomiędzy próbkami.
- Porównanie routingu z v0.4.0 wykazało 79 tych samych nazw komend. Test mock protokołu i reprezentatywne odczyty w grze sprawdzono oddzielnie. Pełnej semantyki 79 komend nie potwierdzono ponownie.

## Audyt niezależny — koszty uchwytów i bezpieczeństwo — 2026-12-15

Na bieżącej gałęzi, zamiast przyjmować ustalenia audytu `890f7a1` bez sprawdzenia, odtworzono i zmierzono pełny skan świata przy każdym `resolveVobHandle`. Porównanie wykonano w izolowanym Gothicu II, slocie 10, z tym samym adaptacyjnym scenariuszem na Goblinie, bez teleportacji. Wariant „przed” (`87698F73…F224`) używał starego pełnego skanu z dodaną wyłącznie instrumentacją; wariant końcowy (`FC67F890…A40A1`) używa krótkiej migawki unieważnianej przy rejestracji/usuwaniu VOB-a i zmianie świata. Nie są to oficjalne wydania.

| Pomiar | Pełny skan, wariant przed | Migawka 50 ms, wariant po |
|---|---:|---:|
| Próbki odstępów klatek QPC | 720 | 3 360 |
| Średni odstęp QPC / zegar silnika | 16,50 / 16,51 ms | 9,31 / 9,31 ms |
| Maksymalny odstęp / odstępy >33 ms | 66,59 ms / 2 | 36,57 ms / 1 |
| `resolveVobHandle` — liczba / średnia | 6 078 / 894 µs | 27 913 / 75,9 µs |
| Rzeczywiste pełne skany świata | 6 078 | 505 |
| Średni koszt skanu, gdy wykonywany | 893 µs | 4 159 µs |
| `combat_controller_tick` — średnia | 5 672 µs | 429 µs |
| `target_ai_observer` — średnia | 97,4 µs | 13,6 µs |

Migawka ograniczyła liczbę pełnych enumeracji o ok. 91,7% w czasie próby, a średni koszt walidacji uchwytu o ok. 91,5%. Sam pełny skan z budową zbioru pozostaje kosztowny, dlatego dalsze ograniczenie częstotliwości jest ważniejsze niż optymalizacja pojedynczego skanu. Obie próby rozpoczęły tę samą fazę `adaptive_waynet_approach`; nie zarejestrowano obrażeń ani ataków, a runner zakończył obserwację po timeoutcie żądania API. To rzeczywisty pomiar aktywnego kontrolera i płynności podczas podejścia, **nie dowód poprawy walki**. Różny czas próbek i liczba klatek ograniczają porównanie średnich FPS; sąsiednie metryki czasów hooków/uchwytów są bardziej miarodajne.

Końcowy runtime potwierdził załadowanie DLL `0.4.5` i obsługę `combat_status`; testbed przywrócił DLL `3A05247F…CA871A`, konfigurację i zapis (bez zmian SHA). Proces Gothica uruchomiony przez test zakończył się. W pierwszym podejściu runner zgłosił błąd weryfikacji pustej ścieżki procesu po jego zamknięciu; poprawiono lokalną procedurę, aby najpierw sprawdzała stan PID i nie zamykała procesu bez weryfikacji pełnej ścieżki.

W tej samej zmianie przeniesiono selektywnie zabezpieczenia z gałęzi cloud: pending NPC/MOB wymusza świeżą walidację uchwytu przed dereferencją; opublikowana odpowiedź z nieusuniętym `request.json` nie pozwala wykonać mutacji drugi raz; etapy runtime pump mają osobne granice błędów. Kontroler przetwarza tylko nowe rekordy z lekkiego indeksu obrażeń zamiast kopiować całą historię JSON w każdej klatce. Przy pełnym buforze zdarzeń zachowuje najpierw obserwacje wynikowe i zdarzenia o wyższym priorytecie kosztem obserwacji okresowych.

Kompilacja MSVC x86 zakończona pomyślnie. Testy: rdzeń walki 32/32, taktyka 71/71, regresje lifecycle 27/27, runner sekwencji 17/17, runner trasy 9/9, watcher 8/8 i blokada klienta 2/2. Testy te potwierdzają kompilację i logikę pomocniczą; nie weryfikują wszystkich ścieżek IPC w awarii ani nowej skuteczności walki. Uruchomienie GitHub Actions dla rewizji z tymi zmianami jest nadal wymagane.

## v0.4.5 — płynność gry i opóźnienia hooków — 2026-12-13

Kryterium akceptacji v0.4.5 obejmuje płynność rzeczywistej rozgrywki. W reprezentatywnych próbach trzeba mierzyć odstępy czasu QPC, czasy hooków, pompy, obsługi żądań, diagnostyki i kontrolera walki oraz odróżniać czas rzeczywisty od zegara silnika. Porównanie no-plugin, plugin-idle, legacy i adaptive powinno używać porównywalnego świata i stanu interakcji. Powtarzalne blokowanie głównego wątku przypisane DevBridge musi zostać usunięte; długi postój gry silnika poza mierzonym hookiem wymaga osobnego przypisania. Sam sukces kompilacji lub automatycznych testów nie zalicza kryterium.

Kandydat x86 E407D527A5125E6872C1FBC0302B2834BBAF0F5F5674DB242B7A005D00B08FA1, wersja API 0.4.5, 79 komend. Publikacja odpowiedzi IPC, wcześniej wykonywana synchronicznie w hooku gry, działa teraz w wątku roboczym. Odczyt i wykonanie komend oraz wszystkie wywołania ZenGin pozostają na wątku gry.

| Warunek | Średni odstęp QPC | p95 | Maksimum / długie odstępy |
|---|---:|---:|---|
| Bez pluginu, 30 s, zegar świata 67–97 s | 16,069 ms | 16,402 ms | 44,141 ms; 3 >33 ms; 0 >50 ms |
| Plugin załadowany, bez walki, 30 s, podobny zegar świata | 19,774 ms | 31,986 ms | 42,238 ms; 2 >33 ms; 0 >50 ms |
| Walka legacy z Goblinem, 13,649 s | 11,176 ms | ≤16,7 ms | 29,445 ms; 0 >33 ms |
| Walka adaptive z Goblinem, 26,836 s | 12,861 ms | ≤20 ms | 37,413 ms; 2 >33 ms; 0 >50 ms |

Próby bezczynne nie są kontrolą jeden-do-jednego: obserwacja bez pluginu pokazała rozmowę/scenę z Xardasem, a średni frameTimeFloatSecs wyniósł 6,236 ms wobec 19,706 ms w próbie z DLL (stosunek odstępu rzeczywistego do czasu silnika 2,577 wobec 1,003). Stan dialogu/sceny nie został potwierdzony jako identyczny. Nie można z tych średnich wywnioskować regresji ani poprawy spowodowanej pluginem.

Odrębna wczesna próba z DLL odnotowała odstęp 425,886 ms przy wejściu do świata. W tym oknie maksimum czasu render hooka wyniosło 2,927 ms, oryginalnego RenderBlit 2,234 ms, a pompy runtime 0,690 ms; ich maksima nie wzrosły. Źródło tego postoju poza zmierzonym hookiem nie jest ustalone. Próba kontrolna bez DLL podczas wczesnego wejścia do świata została przerwana przed potwierdzonym wczytaniem zapisu, ponieważ wejście menu nie uruchomiło ładowania; nie włączono jej do pomiarów, a DLL bazowa została przywrócona. W dwóch walkach na kandydacie nie odnotowano odstępu ponad 50 ms.

Stan kryterium: naprawiono wykazane blokowanie publikacją odpowiedzi IPC i zweryfikowano DLL w runtime, ale płynność pozostaje otwartą bramką akceptacji do czasu dalszej walidacji porównywalnych stanów oraz wyjaśnienia powtarzalnego postoju przejścia świata, jeśli wystąpi ponownie. Dokładne pomiary, limity i identyfikatory prób zapisano w lokalnym raporcie poza repozytorium.

# Odizolowane środowisko testowe
## Końcowa weryfikacja funkcjonalna — dokładna DLL 897E0102 — 2026-12-05

Wersja x86 Release `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`, protokół 1, 79 komend API; macierz zawiera osobne dowody runtime dla 51 komend. Wyniki poniżej pochodzą z dokładnej DLL wydania, o ile nie wskazano inaczej. Rzeczywiste testy wykonano w izolowanym teście Gothic II, na własnym slocie 10; żaden test nie używał GO3 ani GO3 DEV.

- **A — walka:** `combat_engage` pokonał `YGOBBO_GREEN` `w2-v5`: HP celu 20→0, cztery potwierdzone zdarzenia `oCNpc::OnDamage`, pięć prób ataku, bohater 40/40 HP, `reason=target_dead`, `input_released:true`. Sekwencja anulowania kontrolera PASS 6/6 przerwała walkę przed atakiem (0 prób, 0 trafień), zwolniła wejście i pozostawiła działający `ping`. Oddzielny timeout 5 s zakończył się `timed_out` i `input_released:true`. Parowanie i uniki pozostają eksperymentalne.
- **B/F — handel, ekwipunek i sekwencje:** wcześniejsza w tej samej sesji finalizacji sekwencja handlu na tej DLL PASS 23/23: sprzedano sztylet i kupiono strzałę przez normalny dialog Orlana, a `trade.transaction_confirmed` i odczyty stanu potwierdziły wynik. Odrębny test etapował zakup strzały, wywołał `trade_cancel`, uzyskał `rollback_confirmed:true`, przywrócił złoto 0→1 i zwrócił strzałę do zapasu NPC 20→21; zarejestrowano `trade.transfer_rollback` z `confirmed:true`. Cała dodatkowa sekwencja dostała FAIL dopiero dlatego, że próbowała ponowić transfer bez ponownego otwarcia widoku, który `trade_cancel` zamknął. Nie traktować tego błędnego kroku jako dowodu dalszej aktywnej sesji handlu. Sekwencja wyposażenia PASS 7/7 w 15 894 ms; sekwencja wyrzucenia i podniesienia PASS 5/5 w 18 296 ms, sztylet znaleziono jako `w2-v2`, stan ekwipunku zmienił się 1→0→1. Każdy test potwierdził kolejny `ping`.
- **B/C/D/E — NPC, zdarzenia, interakcje i mover:** pięć próbek Xardasa wykryło cztery filtrowalne `world.npc_state_transition`; widoczne w sygnaturze zmiany dotyczyły podstanu/czasu czytania, bez zmiany akcji/rutyny. Nie jest to pełna historia zachowania AI. Na `w2-v19` gracz fizycznie doszedł do touchplate’u i zwykła interakcja wywołała `EVT_XARDAS_SECRET_01`: mover przeszedł `closed`→`opening`→`open`, keyframe 0→1, a wynik potwierdziły obserwacja stanu oraz callbacki moba i movera. Filtr zwrócił 3 żądane zdarzenia; bufor capacity 32 zachował 32 wpisy, zgłosił `overflow:true`, `dropped_total:54`. Nie potwierdzono aktywacji CodeMastera ani innych rodzin triggerów.
- **F/G/I — sekwencje i nawigacja:** na tej DLL fizyczna trasa 23/23 WayNet do touchplate’u przebyła 9 430,636 jednostki w 78 214 ms; wszystkie segmenty zgłosiły `target_reached` i `input_released:true`. Osobna zdrowa trasa 4/4 również przeszła. Próba pomocnicza z jawnym limitem 8 s zatrzymała ostatni segment z `movement_timeout`, 1 143,473 jednostki ruchu i 511,336 do celu; input został zwolniony. To za krótki budżet tej trasy, nie udany odcinek. Bieżące fixture’y runnera tras przechodzą 8/8, w tym śmierć, nieprzytomność, sprzeczne dane, utknięcie i zdrowe zakończenie; tych porażek nie wymuszano na żywo. `-CancelFile` anulowano runtime na read-only sekwencji; odpowiedź `cancelled`, następny krok pominięty, oddzielny kolejny ping przeszedł.
- **C/H — diagnostyka i watcher:** snapshot NPC zwrócił rutynę, bieżącą/następną akcję i stan AI. Watcher na dokładnej DLL zebrał 8 wpisów dla procesu: 7 aktywnych próbek, 1 obserwowany koniec procesu; wszystkie 7 sond API przeszły w 194–395 ms. Ta sesja nie miała źródła zewnętrznych logów na żywo.
- **H — watcher podczas ładowania na dokładnej DLL:** po uruchomieniu watchera rozpoczęto normalne `save_load` własnego slotu 10. Operacja zakończyła się z `result_confirmed:true`, `world_ready:true` po 20 024 ms. Raport zawierał 23 wiersze: 14 `running`, 8 `window_not_responding` sklasyfikowanych jako `loading_or_transition_observed` oraz jeden `exit_observed`. W trakcie przejścia jedna sonda `ping` przekroczyła termin po 6 264 ms; 10 prób pominięto jako `busy`, a 11 sond uzyskało poprawną odpowiedź. Po zakończeniu ładowania API odpowiadało ponownie. To dowód przejściowego timeoutu API podczas ładowania, nie potwierdzenie zawieszenia gry. Zapis testowy i 66 istniejących plików zachowały SHA-256, bazę przywrócono, a po teście nie pozostał proces testbedu.
- **I — fallback strafingu na dokładnej DLL:** po wczytaniu własnego slotu 10 `player_move` 250 ms w lewo przesunęło bohatera o 129,107 jednostki (rzut boczny −128,916), a następnie w prawo o 127,883 (rzut +127,693). Oba ruchy użyły `lateral_heading_forward`, podały 14/11 klatek AI i `input_released:true`, `orientation_restored:true`, `world_matched:true`; HP pozostało 40/40, kolejny `ping` przeszedł. Jest to fizyczny fallback kierunku/chodu, nie natywne `GAME_STRAFELEFT/RIGHT`.
- **Benchmark bezczynności, kontrola bez pluginu:** na tej samej DLL `897E0102` wykonano po dwie świeże sesje bez pluginu i z pluginem, po takim samym 15-sekundowym rozgrzaniu oraz 15-sekundowym próbkowaniu. Średnie CPU Gothica wyniosło 3,23% logicznych procesorów bez pluginu i 2,78% z pluginem (różnica −0,44 punktu procentowego); krótka seria jest podatna na szum i nie dowodzi obniżenia obciążenia. Średnia pamięć prywatna wyniosła ok. 207,7 MiB bez pluginu i 213,0 MiB z pluginem, czyli ok. +5,3 MiB. Wyniki dotyczą menu/testbedu i nie obejmują FPS ani czasu klatki.
- **Benchmark żądań i zdarzeń:** 15 s bez żądań, następnie 45 wywołań (`ping`, `game_state`, `menu_state`) i kolejne 45 przy włączonym rejestrowaniu; wszystkie 90 odczytów zwróciło sukces. Mediana całego wywołania klienta PowerShell: 1 188 ms bez rejestrowania i 1 174 ms z rejestrowaniem; p95 poszczególnych komend 3 879–5 946 ms; przepustowość faz 0,51–0,63 wywołania/s. Opóźnienia obejmują start osobnego procesu PowerShell i lokalny protokół plikowy, a nie sam dispatch pluginu. W tych fazach CPU Gothica wyniosło odpowiednio 2,08% i 1,84%; pojedynczy bufor miał capacity 256, jedno zdarzenie, bez strat.
- **Benchmark aktywnego kontrolera:** na dokładnej DLL, podczas jednej rzeczywistej walki `combat_engage` + 23 odczytów `combat_status`, kontroler pokonał `YGOBBO_GREEN` (HP 20→0, 4 potwierdzone trafienia, 7 prób, bohater 40/40 HP, sterowanie zwolnione). Okno pomiaru 33,096 s; CPU procesu gry 8,71% logicznych procesorów, working set 463,4–471,1 MiB, pamięć prywatna 465,5–475,2 MiB, 39 wątków i maksymalnie 44 942 uchwyty. To pojedynczy przebieg w świecie załadowanej gry, nie porównanie walki z wersją bez pluginu. Prób FPS/czasu klatki nie uzyskano.

## DLL wydania v0.4.0 — build 897E0102

DLL x86 Release SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770` (kompilacja 2026-12-05). Build zakończył się kodem 0; mock protokołu PASS 8/8 grup, 79/79 nazw komend, bez nowej komendy API. Paczka wydania ma 43 pliki: kontrola archiwum i SHA-256 wszystkich pozycji przeszła, a dokładnie ten ZIP został zainstalowany w izolowanym Gothicu. Wypakowana DLL miała oczekiwany hash; klient paczki przeszedł `ping`, `menu_state=MENU_MAIN` i końcowy `ping`, przy wyłączonych uprawnieniach mutujących. Parsowanie wszystkich 10 skryptów PowerShell, 10 sekwencji JSON i walidacja `diagnostic-smoke.json` w trybie `-ValidateOnly` również przeszły. Paczka jest dołączona do publicznego wydania v0.4.0.

## C/D — rozszerzona sygnatura przejść NPC na dokładnej DLL 897E0102 — 2026-12-05

- Izolowany Gothic II, dokładna DLL x86 Release SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`, wersja pluginu 0.4.0/protokół 1. Własny slot 10 wczytał się z `result_confirmed:true`; początkowe `loading` zostało rozstrzygnięte przez `save_status=completed`. Sterowanie gracza, walka, dialog i interakcje ze światem pozostały wyłączone.
- `npc_search` znalazł żywego `NONE_100_XARDAS` (`w2-v3`, 760/760 HP). Pięć próbek `npc_inspect` w ciągu ok. 22 s obserwowało podstan `ZS_READ_BOOKSTAND_LOOP/R/(0) Ref:3` → `(6)` → `(10)` → `(13)` → `(17)`, przy tej samej akcji `ZS_READ_BOOKSTAND`, rutynie `RTN_START_100`, `state_id=9692` i 15 callbackach percepcji.
- Filtrowany `events_read` zwrócił cztery `world.npc_state_transition` (ID 13, 15, 17, 19; `capture_mode=result_observation`, `observation_method=npc_inspect_sampling`). W obu końcach zdarzeń są obecne dodatkowo `dead`, `unconscious`, `target_position`, `other_npc`, `victim_npc`, `item`, `waypoint_name`, `combat_enemy`, `combat_enemy_hostile` i `combat_focus`. W tym przebiegu zmieniał się podstan; nowe pola kontekstowe pozostawały stabilne/null. To potwierdza ich porównanie/serializację, nie zmianę celu, relacji bojowej ani pełną historię AI.
- `events_stop` zwrócił recording false; końcowy `ping` był poprawny i świat gotowy. Wszystkie 66 plików w drzewie zapisów zachowały SHA-256, w tym slot 10 i kopia `saves/current`; przywrócono bazową Autorun DLL (`3A05247F…CA871A`), konfigurację (`A3B4D36D…2FA87C`) oraz niezmienioną System DLL (`C8FD0166…5C7FA`). Po zamknięciu sesji nie pozostał żaden proces testbedu.
- Szczegółowe artefakty i ewidencja procesów pozostają lokalne i są wyłączone z paczki. Smoke-install finalnego archiwum opisano poniżej.

## Paczka wydania — smoke-install dokładnej DLL 897E0102 — 2026-12-05

- Wcześniejszy smoke-test ZIP-u z 35 pozycjami potwierdził uruchomienie tej samej DLL; archiwum przebudowano później po odświeżeniu dokumentacji. ZIP wydania z 43 pozycjami został następnie ponownie zainstalowany i sprawdzony: dokładny SHA-256 ZIP-u znajduje się w dołączonym `SHA256SUMS-v0.4.0.txt`, a DLL w archiwum miała SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`.
- W finalnej instalacji `ping` zgłosił `plugin_version=0.4.0`, `protocol_version=1`, `world_ready=true`; `menu_state` zwrócił `MENU_MAIN`, a końcowy `ping` przeszedł. Sterowanie postacią, menu, zapisami, dialogiem, kamerą, scenariuszem i interakcjami ze światem pozostało wyłączone. Wszystkie 66 plików zapisów zachowały SHA-256; bazowa DLL/config/System DLL przywrócono lub potwierdzono bez zmian, kopie `saves/current` odtworzono z własnego slotu 10, a po teście nie pozostał proces testbedu.
- To smoke-install potwierdza skład paczki, klienta, uruchomienie pluginu oraz odczyty podstawowe, nie pełną regresję wszystkich modułów. Test zgodności v0.3.0 na tej samej DLL i archiwum opisano w kolejnym wpisie. Nie wdrożono pluginu do GO3 ani GO3 DEV.

## I — zgodność wsteczna na dokładnej DLL 897E0102 — 2026-12-05

- Po instalacji paczki i wczytaniu własnego slotu 10 przez normalne menu Gothica test zgodności przeszedł 7/7 kontroli: `ping`/protocol 1, legacy `vob` dla `PC_HERO`, `raycast`, `raycast_batch`, `surface_grid` (9 próbek), `camera_get` i bezpieczne `camera_restore`. Końcowy `ping` potwierdził gotowość świata.
- Test dotyczył DLL SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770` z finalnej paczki ZIP. Wszystkie pliki zapisów zachowały SHA-256, bazowa DLL/config/System DLL zostały odtworzone lub pozostały bez zmian, a liczba procesów testbedu po sprzątaniu wyniosła 0. Jest to reprezentatywny test zgodności, nie wyczerpująca walidacja wszystkich zachowań v0.3.0.

## G — fixture helpera trasy po nieprzytomności gracza — wcześniejsza DLL 57170021 — 2026-12-05

- `Invoke-DevBridgeRoute.ps1` sprawdza flagę `life.unconscious` w obowiązkowej obserwacji po pozornym dotarciu do waypointu. Gdy gracz jest nieprzytomny, segment i trasa kończą się `FAILED`, powód to `player_unconscious`, wynik zawiera `player_unconscious:true`, a dalszy ruch nie jest wysyłany. Wpis trasy odróżnia ten stan od `player_died`.
- Walidacja fixture przeszła 8/8: śmierć z obserwacji, nieprzytomność po pozornym dotarciu, sprzeczna odpowiedź z HP0 lub `player_dead`, śmierć z odpowiedzi ruchu, jawne `player_dead`, utknięcie oraz zdrowa trasa. W przypadku nieprzytomności potwierdzono `FAILED`, `player_died:false`, `player_unconscious:true`, `all_waypoints_reached:false`, `input_released:true`.
- To wynik automatycznej walidacji helpera, nie test rzeczywistej nieprzytomności w Gothicu. Weryfikacja helpera dotyczyła DLL 57170021 (wtedy bieżącej), API79; obecny build to 897E0102. Wtedy lokalny ZIP nie był smoke-installowany po zmianie helpera.

## Wcześniejszy kandydat ZIP 57170021 — smoke-install — 2026-12-05

- `scripts/package.ps1` zbudował lokalny ZIP z 35 pozycjami manifestu, jawnie przypięty do SHA DLL `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. Kontrola archiwum zweryfikowała liczbę pozycji, sumy SHA-256 wszystkich plików oraz zgodność spakowanej i rozpakowanej DLL.
- Wypakowaną DLL uruchomiono wyłącznie w izolowanym isolated testbed. Pakietowy `ping` zwrócił `ok=true`, `plugin_version=0.4.0`, `protocol_version=1` i `world_ready=true`; zdolności zmieniające stan pozostały wyłączone. Pakietowy `menu_state` zwrócił `MENU_MAIN`.
- Weryfikacja statyczna pakietu potwierdziła sekwencję diagnostyczną 7/7 kroków bez mutacji oraz poprawne parsowanie klienta, runnera sekwencji, helpera trasy i watchera. Był to test instalacji i podstawowego odczytu, nie pełna regresja modułów.
- Wszystkie 60 istniejących zapisów zachowały SHA-256; bazową DLL, konfigurację, DLL systemową i stan odpowiedzi przywrócono. Tymczasowy kanał wymiany zarchiwizowano bez żądania ani blokady; po sprzątaniu działało 0 procesów testbedu.
- Po dodaniu tego wpisu lokalne archiwum kandydata odtworzono, aby zawierało aktualne dokumenty. Smoke-install potwierdza DLL i klienta z poprzedniego archiwum; przy odtworzeniu ich zawartość i SHA DLL nie uległy zmianie, ale nie uruchamiano ponownie gry. Kontrola budowy zweryfikowała manifest i sumy plików nowego archiwum. Nie wykonano publikacji, push, tagowania ani wdrożenia; benchmark wydajności nadal nie istnieje.

## I — boczny ruch w obie strony na dokładnej DLL 57170021 — 2026-12-05

- Izolowany Gothic II, własny slot10, dokładna DLL x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, API79. Pluginu nie przebudowano. `allow_player_control` włączono jawnie wyłącznie w lokalnym testbedzie; próba odbyła się bez walki.
- Przy pierwszym krótkim ruchu `strafe_left`: pozycja `[30673.412,4548.370,-19592.996]`→`[30642.320,4541.945,-19718.943]`, `distance_moved=129.887`, boczna projekcja −129.700, 17 klatek AI, `reason=duration_elapsed`. `strafe_right`: `[30642.320,4541.890,-19718.943]`→`[30672.832,4548.006,-19596.152]`, `distance_moved=126.673`, projekcja +126.493, 13 klatek AI, `reason=duration_elapsed`.
- Oba kierunki miały poprawny znak bocznego ruchu, `input_released:true`, `orientation_restored:true`, `world_matched:true`. HP pozostało 40/40, postać żyła, a końcowy `ping` przeszedł. Po odświeżeniu pomiaru kolizji z bieżącej pozycji druga strona wróciła blisko punktu startowego.
- Potwierdzono implementacyjną metodę fallback `lateral_heading_forward`, która ustawia boczny kierunek i przesuwa naprzód, po czym przywraca orientację. Natywne wejście silnika `GAME_STRAFELEFT/RIGHT` nadal nie jest potwierdzone. Wszystkie 60 zapisów zachowały SHA-256, baseline DLL/config/System DLL przywrócono, świeży kanał wymiany zarchiwizowano bez request/lock, procesów testbedu: 0. Nie wykonano benchmarku ani testu paczki.

## C/D — obserwacja przejścia stanu AI i zdarzeń na dokładnej DLL 57170021 — 2026-12-05

- Izolowany Gothic II, własny slot 10, dokładna DLL x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, API79. Pluginu nie przebudowano. Test pominął trasę; capability potwierdziły, że sterowanie postacią pozostało wyłączone. Użyto menu i `save_load`, bez ruchu gracza ani interakcji ze światem.
- `npc_search` znalazł żywego NPC `NONE_100_XARDAS`. `npc_inspect` zwrócił AI/rutynę/akcję i percepcję; odczytano 15 zarejestrowanych callbacków percepcji. NPC miał 760/760 HP i pozostał żywy.
- Zdarzenie obserwacji `world.npc_observed` przeszło walidację, a filtrowane, powtarzane odczyty `npc_inspect` wykryły i wyemitowały `world.npc_state_transition` z `capture_mode=result_observation`, metodą `npc_inspect_sampling` i uchwytem `w2-v2`. Stan zmienił się z `ZS_READ_BOOKSTAND_LOOP/R/(3) Ref:5` na `ZS_READ_BOOKSTAND_LOOP/R/(8) Ref:3`; `state_id` pozostał 9692, a akcja `ZS_READ_BOOKSTAND` i rutyna `RTN_START_100` nie zmieniły się. To potwierdza próbkowane przejście podstanu, nie zmianę akcji, celu AI ani kolejki.
- W tej samej sesji `trigger_search` znalazł 130 triggerów i wykonano 3 inspekcje; `vob_search` znalazł 2 movery i wykonano 1 inspekcję. Filtr zdarzeń zwrócił wyłącznie żądany typ; ring o pojemności 32 zgłosił przepełnienie i 11 odrzuconych rekordów. `events_stop` i końcowy `ping` przeszły. Nie aktywowano triggera ani movera.
- Slot 10 i wszystkie 60 wcześniejszych zapisów zachowały SHA-256; przywrócono baseline DLL/config/System DLL. Świeży kanał wymiany zarchiwizowano bez request/lock; procesów testbedu po sprzątaniu: 0. Nie wykonano benchmarku ani testu paczki.

## E/G/D — fizyczne dojście do touchplate i mover na dokładnej DLL 57170021 — 2026-12-05

- Izolowany Gothic II, własny slot 10, dokładna DLL x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, API79. Pluginu nie przebudowano. Polecenia `-SkipRoute -SkipChestInteraction` pominęły osobny route-helper probe i niezwiązany test skrzyni; fizyczna 23-odcinkowa trasa do switcha była wykonywana.
- Pierwsza próba tej samej trasy używała w lokalnym harnessie jawnego limitu 8 000 ms i skończyła się po drugim odcinku `movement_timeout`: ruch 1 125,781 jednostki, pozostało 497,804, `input_released:true`, HP40/40. Interakcji nie wysłano. Było to ograniczenie testowego limitu, nie regresja DLL. Po ustawieniu 15 000 ms, zgodnie ze sprawdzonym limitem odcinka, trasa ukończyła się 23/23 `target_reached`, wszystkie wejścia zwolnione, 9 432,470 jednostki w 77 985 ms. Start `[30673.4121,4548.3662,-19592.9961]`, koniec trasy `[30259.2676,5247.3618,-14680.6152]`, HP40/40, gracz żył.
- Końcowe podejście do switcha w2-v19 przesunęło gracza z `[30259.2676,5247.3818,-14680.6152]` do `[30260.9102,5248.9502,-14614.0371]`: 66,617 jednostki, `target_reached`, dystans końcowy do celu 110,406 przy tolerancji120, `input_released:true`, HP40/40. `vob_interact` zwróciło tylko `submitted`, `result_confirmed:false`, `result_requires_observation:true`; odległość interakcji wynosiła 110,341.
- Późniejszy `world.vob_interaction_confirmed` oraz odczyt switcha potwierdziły stan/target `0/0→1/1`. Zwykła interakcja switcha `oCMobSwitch` w schemacie `TOUCHPLATE` uruchomiła `world.mob_trigger_callback`; mover `EVT_XARDAS_SECRET_01` przeszedł `closed`, keyframe0, Y5140,820 → `open`, keyframe1, Y5720,820 (+580). Zaobserwowano także `world.mover_callback`; końcowa walidacja `touchplate_mover_final_state_confirmed`. Nie jest to dowód aktywacji CodeMastera: callback CodeMastera nie wystąpił.
- Diagnostyka znalazła 130 triggerów i 2 movery; wykonano 3 inspekcje triggerów oraz inspekcję movera. Filtrowanie eventów przeszło, ring capacity32 raportował 54 odrzucone rekordy; `events_stop` i końcowy `ping` przeszły. NPC Xardas został odczytany jako snapshot; w tej próbie nie zaliczono dynamicznej zmiany AI.
- Slot10 i wszystkie 60 wcześniejszych zapisów zachowały SHA-256; przywrócono baseline DLL/config/System DLL. Świeży kanał wymiany zarchiwizowano bez request/lock; po nieskutecznym zamknięciu okna i Alt+F4 zamknięto wyłącznie zweryfikowany proces testbedu. Końcowo: 0 procesów testbedu. Nie wykonano benchmarku ani testu paczki.

## H — obserwacja `save_load`, przejścia i odzyskania API na dokładnej DLL 57170021 — 2026-12-05

- W izolowanym Gothicu, na własnym slocie 10 i dokładnej DLL x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, watcher zebrał 26 próbek procesu: 14 `running`, 11 `window_not_responding` podczas obserwowanego `loading_or_transition` i 1 `exit_observed`. Walidacja watchera zwróciła `pass:true`; watcher zakończył się kodem 0.
- `save_load` slotu 10 został przyjęty z `ok:true`, `status:loading`; późniejszy `save_status` potwierdził `status:completed`, `result_confirmed:true`, `world_ready:true` po 24 946 ms. W trakcie przejścia jedna sonda `ping` przekroczyła termin, 12 prób pominięto z powodu zajętego jednożądaniowego kanału, a 12 sond uzyskało zgodną odpowiedź. Po przejściu kolejne odpowiedzi `ping` potwierdziły ponowną dostępność API; czasy udanych sond wyniosły 155–1 129 ms.
- Brak odpowiedzi okna i timeout pojedynczej sondy wystąpiły w próbkach przejścia. Gra później ponownie odpowiadała, a `save_status` i `ping` potwierdziły zakończenie operacji i gotowość świata; nie ma dowodu awarii ani trwałego zawieszenia. Telemetria tej krótkiej sesji nie jest benchmarkiem.
- Slot 10 oraz wszystkie 60 wcześniejszych zapisów zachowały SHA-256. Przywrócono bazową DLL Autorun, konfigurację, System DLL oraz stan odpowiedzi; tymczasowy kanał wymiany zarchiwizowano bez request/lock. Zamknięcie okna i kierowany Alt+F4 nie zadziałały, więc po weryfikacji PID i pełnej ścieżki harness zamknął wyłącznie swój proces Gothica. Po teście nie pozostał żaden proces testbedu.
- Nie zmieniono kodu ani DLL: nadal 79 komend API i SHA `57170021…D5A4`. Wynik potwierdza obserwację procesu, klasyfikację przejścia, sondy API i odzyskanie po wczytaniu na tej DLL. Runtime czyszczenia własnej wygasłej sondy dokładnie po utracie API i wyjściu procesu oraz odczyt nowego wpisu logu zewnętrznego pozostają otwarte.

## G/I — timeout sterowania w fazie stabilizacji na dokładnej DLL 57170021 — 2026-12-05

- Rozszerzony test sterowania uruchomiono w izolowanym Gothicu po jawnym włączeniu `allow_player_control`, na własnym slocie 10 i exact x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. To zmiana skryptu testowego; kod pluginu i 79 komend API pozostały bez zmian.
- Zwykłe `player_move forward` przeszło z `[30673.4121,4548.3833,-19592.9961]` do `[30431.5059,4536.5620,-19538.7070]`: 248.205 jednostki, 40 klatek AI, `duration_elapsed`, `input_released:true`.
- `player_walk_to` przesunęło gracza z `[30431.5059,4536.5684,-19538.7070]` do `[30467.4180,4540.0952,-19549.9746]`: 37.803 jednostki; cel osiągnięto w tolerancji (13.717 przy tolerancji 45), po stabilizacji 763 ms, `input_released:true`, HP 40/40. Następny `player_state` różnił się od końca odpowiedzi o 0.013 jednostki.
- Nowy probe opublikował `player_move` o czasie wejścia 450 ms i terminie requestu 550 ms. Bieżąca DLL zwróciła `error_code/reason=movement_timeout` 17 ms po rozpoczęciu fazy stabilizacji, zanim pozycja osiągnęła 200 ms stabilności (`position_settled:false`). Ruch wyniósł 110.517 jednostki od `[30592.3535,4546.9741,-19579.7227]` do `[30700.2813,4546.4658,-19603.5000]`; `input_released:true`. Kolejny `ping` przeszedł, a kontrola stanu potwierdziła, że postać nie była martwa ani nieprzytomna.
- W tej samej regresji kontrolowane anulowanie `player_move` zwróciło `cancelled`, zwolniło wejście po 244 ms stabilizacji, a kolejny `ping` przeszedł. Zdrowy ruch, dojście do celu, anulowanie, wygasły termin i odzyskanie API zakończyły się PASS.
- Wszystkie 60 istniejących zapisów zachowało SHA-256; przywrócono baseline DLL/config/System DLL i response, świeży kanał wymiany zarchiwizowano bez request/lock, procesów testbedu pozostało 0. Nie wykonano benchmarku ani testu paczki.

## G/D/C/E — trasa i diagnostyka runtime na dokładnej DLL 57170021 — 2026-12-05

- Izolowany Gothic II, własny slot 10, dokładna DLL x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. Przebieg `Invoke-RouteEventsRuntime-57170021.ps1` przeszedł po zwiększeniu limitu odcinka do 15 000 ms. Jedno zlecenie zaplanowało WayNet `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01` (koszt grafu 4 285; graf nie dowodzi przechodniości). Gracz zaczął 377,485 jednostki od punktu startowego; osiągnął punkt startowy i trzy kolejne waypointy: 4/4 `target_reached`, wszystkie `input_released:true`, ruch odpowiednio 246,291; 857,906; 955,706; 1 525,254, łącznie 3 585,158 jednostki. Ostatni odcinek trwał 11 022 ms. Cały przebieg z obserwacjami zajął 37 592 ms; HP 40/40, bez śmierci i przerwania walką.
- Przy wcześniejszym limicie 8 000 ms, na tej samej DLL i trasie, pierwsze trzy odcinki osiągnęły cele, lecz czwarty zwrócił `movement_timeout` po 8 521 ms, z pozostałym dystansem 514,589 i `input_released:true`; gracz nadal miał 40/40 HP. Wydłużenie domyślnego budżetu do 15 sekund jest zmianą klienta PowerShell; nie zmienia DLL ani protokołu. Test walidacyjny helpera sprawdził wartość wysyłaną w żądaniu.
- Po zmianie klienta powtórzono tę samą trasę bez parametru `-DurationMs`, a więc z nowym domyślnym limitem 15 000 ms. Osiągnięto 4/4: 246,117; 857,823; 954,342; 1 525,186 jednostki, łącznie 3 583,468, 38 059 ms wraz z obserwacjami. Czasy segmentów: 2 350, 6 720, 7 150 i 10 940 ms. Wszystkie zwróciły `target_reached` i `input_released:true`; HP40/40, wynik `COMPLETED`, `all_waypoints_reached:true`. To bezpośrednio potwierdza użycie nowej wartości domyślnej w uruchomionym Gothicu.
- Diagnostyka NPC znalazła Xardasa; `npc_inspect` zwrócił jego bieżącą rutynę/akcję i pola AI. To snapshot, bez potwierdzenia przejścia AI w tej sesji. `trigger_search` znalazł 130 triggerów i 2 movery; trzy inspekcje triggerów oraz inspekcja movera zwróciły metadane. Nie aktywowano triggera ani movera. Filtr exact-type zwrócił zdarzenia `world.trigger_observed`. Po overflow buforu capacity 32 raportował `dropped_total:7`, `oldest_event_id:8`, `latest_event_id:39` i 32 zachowane rekordy. `events_stop` i kolejny `ping` przeszły.
- Cleanup: slot 10 i wszystkie wcześniejsze save’y zachowały SHA-256. Baseline Autorun DLL, konfigurację, odpowiedź i System DLL przywrócono; świeży kanał wymiany zarchiwizowano bez request/lock. Proces gry i procesy pomocnicze zapisano w prywatnym dzienniku; po nieskutecznej próbie normalnego zamknięcia i Alt+F4 zweryfikowano tożsamość procesu testbedu i zamknięto wyłącznie jego. Końcowo nie pozostał żaden proces testbedu. Szczegółowe artefakty pozostają wyłącznie w lokalnym, ignorowanym katalogu dowodów.
- Wynik trasy 15 s jest pozytywny dla tej konkretnej ścieżki; nie potwierdza śmierci, utknięcia, przeszkód ani anulowania trasy w żywej grze. Wynik 8 s pozostaje udokumentowaną wcześniejszą porażką w tym samym przebiegu prac. Nie wykonano benchmarku ani paczki.

## B/F — rzeczywisty handel z Orlanem na dokładnej DLL 57170021 — 2026-12-05

- Izolowany Gothic II, własny slot 10, DLL x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. Sekwencja `trade-regression-57170021-buy-commit-run1.pl.json` zakończyła się `PASS` 23/23 w 58 547 ms. Po normalnej ścieżce dialogu otwarto handel Orlana; transfery były etapowane i zatwierdzone przez `trade_commit`.
- Sprzedaż sztyletu (instance ID 6760): przed zatwierdzeniem gracz miał 1, Orlan 0; po zatwierdzeniu gracz 0, Orlan 1, złoto 0→1, `result_confirmed:true`. Kupno strzały (instance ID 7083): NPC 21→20, ekwipunek gracza 0→1, złoto 1→0, `transaction_confirmed:true`. Odczyt końcowy zawierał jedną `ITRW_ARROW`; `trade.transaction_confirmed` potwierdziło `item_confirmed:true`, a końcowy `ping` zwrócił `ok:true`, `world_ready:true`. Sekwencja użyła setupowego `player_teleport` przez `oCNpc::BeamTo`: pozycja początkowa `[30673.4121,4548.4663,-19592.9961]`, pozycja rzeczywista `[38151.0195,3921.3877,-2669.1619]`, odległość 18 512,807; teleport nie jest zaliczany jako przejście trasy.
- Slot 10 i wszystkie 60 istniejących save’ów zachowały SHA-256. Po wczytaniu gry utworzyła się kopia robocza `saves/current`; harness porównał ją z własnym slotem 10 i zarchiwizował. Baseline Autorun DLL (`3A05247F…`), konfiguracja (`A3B4D36D…`), System DLL (`C8FD0166…`) i brakującą wcześniej odpowiedź odtworzono/zweryfikowano. Test używał świeżego kanału wymiany i nie dotykał historycznego kanału domyślnego; kanał zarchiwizowano bez request/lock. Proces gry i helpery zostały zapisane w prywatnym logu, zamknięte, końcowa liczba procesów testbedu 0.
- Nie dodano komendy API ani nie zmieniono DLL: liczba pozostaje 79, SHA pozostaje `57170021…D5A4`. To jest potwierdzenie handlu z jednym handlarzem w tym slocie. Wyposażenie, drop, dodatni test zamkniętego obiektu i inne zestawy towarów pozostają osobnymi kryteriami. Nie wykonano benchmarku ani paczki.

## A/F — regresja pierwszego trafienia na dokładnej DLL B3F2EEF0 — 2026-12-05

- Izolowany Gothic, własny slot 10, aktualna DLL x86 Release SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`. Sekwencja `combat-smoke.pl.json` zakończyła się `PASS` 8/8 w 34 825 ms; wykonała odczyty stanu, wyszukanie celu, rozpoczęcie rejestracji, sprawdzenie ekwipunku, wyposażenie i dobycie sztyletu, a następnie ograniczony kontroler `combat_engage`.
- Owca `w2-v2` rozpoczęła z 10 HP. `combat_engage` (`stop_condition:first_hit`) wykonał 1 próbę i uzyskał 1 potwierdzone trafienie; HP celu spadło 10→5 (`target_hp_loss=5`), HP gracza pozostało 40/40, `input_released:true`, powód `first_hit`. `events_read` znalazł `combat.damage_resolved` z `capture_mode:engine_hook`, źródłem `oCNpc::OnDamage`, `actual_hp_loss=5`, `health_before=10`, `health_after=5` i `hp_loss_confirmed:true`. To potwierdza rzeczywiste trafienie na B3, nie pokonanie celu.
- Raport harnessu: `PASS`, 8/8 kroków, 0 błędów; końcowe `events_stop`, `combat_state`, odczyt ekwipunku i `ping` przeszły. Lokalny raport: `local evidence directory (excluded from package)`.

## A/F — regresja anulowania kontrolera na dokładnej DLL B3F2EEF0 — 2026-12-05

- Osobna sekwencja `combat-cancel.pl.json` w izolowanym Gothicu, na własnym slocie 10 i tej samej dokładnej DLL B3, zakończyła się `PASS` 6/6 w 10 019 ms. Kontroler został anulowany przed wykonaniem ataku: `status=cancelled`, `reason=cancelled`, 0 prób i 0 trafień; cel `w2-v2` pozostał przy 10/10 HP, gracz przy 40/40 HP. `input_released:true`; odczyt stanu po anulowaniu i następujący `ping` przeszły.
- Ta regresja potwierdza bezpieczne anulowanie i odzyskanie kanału po anulowaniu. Nie jest testem timeoutu ani zmiany świata podczas aktywnego kontrolera. Lokalny raport: `local evidence directory (excluded from package)`.

W obu przebiegach slot 10 wczytano i potwierdzono. Nie zapisano gry; wszystkie 60 istniejących zapisów zachowało SHA-256. Baseline Autorun DLL (`3A05247F…`), konfiguracja (`A3B4D36D…`), System DLL (`C8FD0166…`) i response przywrócono. Własne procesy helperów oraz Gothic process ID (`[local testbed path]`) zapisano w prywatnym logu; po nieskutecznym normalnym zamknięciu i Alt+F4 zamknięto tylko zweryfikowany PID/ścieżkę. Końcowo: 0 procesów testbedu, brak request/lock w świeżym kanale. Domyślny wygasły request pozostał nietknięty.

## C/D/G — ponowny runtime route helpera, NPC i eventów na B3F2EEF0 — 2026-12-05

Przebieg `Invoke-JournalEventsRuntime-B3F2EEF0.ps1` zakończył się kodem 0 na dokładnej DLL B3. Użył świeżego, jednorazowego katalogu wymiany przez lokalną konfigurację testbedu; poprzedni domyślny request pozostał nietknięty. Route helper przeszedł `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01`: 4/4 odcinki, 3 506,387 jednostki ruchu, 10 793 ms, każdy `target_reached` i `input_released:true`, HP 40/40, bez przerwania walką. To zdrowa trasa, nie test śmierci ani utknięcia.

Raport helpera wykazał próbkowaną zmianę podstanu Xardasa `(43) Ref:3`→`(48) Ref:3`; akcja `ZS_READ_BOOKSTAND`, rutyna `RTN_START_100` i 15 aktywnych callbacków percepcji pozostały stałe. Dwa jawne odczyty dziennika zwróciły dwa `world.journal_observed`; strona się nie zmieniła, więc `world.journal_state_transition` nie zaobserwowano. Filtrowanie eventów i ring capacity 32 przeszły walidację, `dropped_total:12`. Wykonano 3 inspekcje triggerów i 1 movera; nie aktywowano ich w tym przebiegu.

Poprawiony harness zapisał route helper process ID, zweryfikowaną pełną ścieżkę PowerShell oraz exit 0 w prywatnym sidecarze i dzienniku procesu. Gothic process ID, `[local testbed path]`, zamknął się po nieskutecznym normalnym zamknięciu i Alt+F4; końcowa kontrola wykazała 0 procesów. Konfigurację i bazową Autorun DLL przywrócono do SHA `A3B4D36D…` i `3A05247F…`; wszystkie 60 istniejących zapisów zachowało SHA-256. Świeży katalog wymiany nie zawiera request ani lock. Wcześniejszy wygasły request w domyślnym katalogu nadal istnieje bez zmian. Artefakt: `local evidence directory (excluded from package)`.

## H — częściowy runtime watchera na DLL B3F2EEF0 — 2026-12-05

Watcher zebrał 14 próbek: 3 `running`, 10 `loading_or_transition_observed` równolegle z brakiem odpowiedzi okna oraz 1 `exit_observed`. Zakończył się kodem 0; odnotowano 2 poprawne probe i 1 `timeout_observed`. Główne ładowanie slotu 10 zostało przyjęte (`status=loading`), ale harness nie uzyskał końcowego `save_status`: jego zapytanie klienta napotkało niezakończony request i zostało zachowane. Cały harness zakończył się błędem, dlatego nie jest to pełny PASS cyklu ładowania.

Po wyjściu procesu pozostał wygasły request `ping` watchera bez pasującego znacznika anulowania; poprzednia reguła cleanupu wymagała obu. PID gry 1520 i jego pełna ścieżka w testbedzie, PID watchera 1028 oraz PID harnessu 1056 zostały zarejestrowane; wszystkie zakończyły działanie. 60 zapisów nie zmieniło SHA-256, bazowe pliki DLL/konfiguracji/odpowiedzi przywrócono, ale request pozostał. Nie pozostał proces ani lock. Późniejsza poprawka klienta usuwa tę zależność od znacznika tylko dla własnego, wygasłego probe po potwierdzonym wyjściu procesu; sprawdza ją fixture automatyczny, nie nowy runtime Gothica. Artefakt: `local evidence directory (excluded from package)`.

W odizolowanym Gothicu, na dokładnej DLL `B3F2EEF0`, wczytano własny slot 10. Podczas rejestrowania dwa jawne odczyty `journal_read` (`section=missions`, `offset=0`, `limit=5`) zwróciły tę samą jedną misję `Das Auge Innos` ze statusem `running` i jednym wpisem. Powstały dwa filtrowalne `world.journal_observed` w trybie `result_observation`; metadane zdarzeń zawierały fingerprint wpisu bez tekstu. `events_start` zwróciło kategorię `journal_observation`. Nie zmieniła się strona dziennika, dlatego w tym przebiegu nie zaobserwowano `world.journal_state_transition`; jego wykonanie runtime pozostaje niepotwierdzone.

Ten sam przebieg potwierdził na tej DLL próbkowane przejście podstanu Xardasa (`ZS_READ_BOOKSTAND_LOOP/R/(8) Ref:3`→`.../(12) Ref:3`), 3 pasywne inspekcje triggerów, 1 inspekcję movera, dokładny filtr zdarzeń oraz overflow pierścienia capacity 32 (13 utraconych wpisów). Nie aktywowano triggera ani movera; trasa była pominięta. Test jest dowodem dla wymienionych ścieżek, nie pełną regresją wszystkich komend.

Harness `Invoke-JournalEventsRuntime-B3F2EEF0.ps1 -SkipRoute` zakończył się kodem 0. process ID (`[local testbed path]`) zweryfikowano; normalne zamknięcie i kierowany Alt+F4 nie zadziałały, więc po ponownym sprawdzeniu PID i ścieżki zamknięto tylko ten proces. Wszystkie istniejące pliki zapisów zachowały SHA-256. Baseline Autorun DLL `3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`, konfiguracja `A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C`, System DLL `C8FD0166E418CF7BFC3058CD52D2C4008C48553932B3EC55B3696BBB6685C7FA` i response przywrócono; request/lock nie pozostały, procesów testbedu 0. Artefakt lokalny: `local evidence directory (excluded from package)`.

## B/D/F — handel, zdarzenie transakcji i runner ekwipunku na DLL B3F2EEF0 — 2026-12-05

W dwóch osobnych przebiegach izolowanego Gothica, na dokładnej DLL `B3F2EEF0`, wczytano testowy slot 10 i wykonano sekwencje bez zapisywania gry. Sekwencja `equipment-change.pl.json` przeszła 7/7 kroków w 22 004 ms: odczyt stanu, wyposażenie sztyletu, dobycie, schowanie, zdjęcie wyposażenia i końcowy odczyt ekwipunku. Odczyty silnika potwierdziły każdą zmianę; dobycie i schowanie zgłosiły `input_released:true`, a `inventory_unequip` potwierdziło wynik. Sztylet pozostał w ekwipunku, broń była schowana, a końcowy `ping` potwierdził gotowy świat.

Sekwencja handlu Orlana przeszła 23/23 kroki w 62 775 ms. Przygotowanie użyło player_teleport w izolowanym teście; dialog i same transakcje użyły normalnych operacji gry. Zwykłym dialogiem i interfejsem handlu zatwierdzono sprzedaż jednego sztyletu (ekwipunek 1→0, złoto 0→1), a następnie zakup jednej strzały (zapas NPC 21→20, ekwipunek gracza 0→1, złoto 1→0). Zdarzenie `trade.transaction_confirmed` potwierdziło zakup; końcowy ekwipunek zawierał jedną strzałę i nie zawierał sztyletu. Końcowy `ping` przeszedł.

Po obu przebiegach bazowa DLL, konfiguracja i System DLL zostały przywrócone; 60 istniejących plików zapisów zachowało swoje SHA-256, nie pozostał request ani lock, a kontrola końcowa wykazała 0 procesów testbedu. Są to bezpośrednie wyniki runtime DLL B3, a nie kompilacji 8D.

## Regresja helpera trasy — DLL B3F2EEF0 — 2026-12-05

Po zmianie `Invoke-DevBridgeRoute.ps1` testy helpera przeszły 7/7. Fixture’y symulowały sprzeczne odpowiedzi `ok:true`, `target_reached:true` z `player_health_end:0` oraz z `error_code=player_dead`, a następujący po nich `player_state` pokazywał żywego gracza; oba przypadki zwróciły `FAILED`, `player_died:true`, `all_waypoints_reached:false`, `reason=player_dead`, `input_released:true`. Pozostałe przypadki śmierci, utknięcia i zdrowej trasy także przeszły. To test automatyczny, nie symulacja w Gothicu.

Na dokładnej DLL `B3F2EEF0` zdrowa trasa w odizolowanym Gothicu przeszła po jednym zleceniu `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01`: 4/4 odcinki, 3 514,286 jednostki ruchu, 22 812 ms, każdy `target_reached`/`input_released:true`, HP 40/40, `player_died:false`, `all_waypoints_reached:true`. Start znajdował się 377,485 jednostki od waypointu startowego. Test nie wywoływał śmierci; runtime wykrywania śmierci po waypointcie nadal jest otwarty.

process ID (`[local testbed path]`) zweryfikowano; normalne zamknięcie i Alt+F4 nie zadziałały, po ponownej weryfikacji zamknięto tylko ten proces. Wszystkie istniejące save SHA pozostały niezmienione; baseline DLL/config/System DLL/response przywrócono, request/lock brak, końcowo 0 procesów. Artefakt `journal-events-runtime-B3F2EEF0-20261205-032219/`. Ten wcześniejszy przebieg nie rejestrował PID route helpera; poprawiony harness i potwierdzony wpis PID/path/exit znajdują się w późniejszym przebiegu opisanym wyżej.

## Poprzednia kompilacja v0.4.0 — build 8D79A7F7 (lokalna, nieopublikowana)

DLL x86 Release SHA-256 `8D79A7F792BB88110648005D91E2AEECCDC7E31889F30CD242E5139E38F55EE1` (kompilacja 2026-12-05 00:18). Build zakończył się kodem 0; pozostały ostrzeżenia istniejące w zależnościach i nagłówkach MSVC/Union/Gothic API. Liczba komend API nadal wynosi 79.

W izolowanym Gothicu na dokładnej DLL `8D79A7F7`, własny slot 10, pasywne `trigger_inspect` CodeMastera `EVT_ORNAMENT_CODEMASTER_BIGFARM_01` (`w2-v3`) zwróciło nazwę celu `EVT_ORNAMENT_TRIGGER_BIGFARM_01`, trzy skonfigurowane przełączniki oraz trzy rozwiązane referencje do VObów klasy `oCMobSwitch`. Flagi `order_relevant`, `untrigger_cancels` i `first_false_is_failure` miały wartość false; licznik aktywowanych slave’ów wynosił 0, lista uchwytów była pusta. `trigger_search` przeskanował 130 triggerów bez ucięcia i znalazł 6 CodeMasterów. Trzy inspekcje, dokładny filtr `world.trigger_observed`, overflow pierścienia o pojemności 32 (7 utraconych wpisów) oraz kolejny `ping` przeszły.

Test był pasywny: nie aktywowano CodeMastera ani movera. Potwierdza kompilację i kształt/odczyt nowych pól, ale nie `OnTrigger`, efekt triggera ani ruch movera. W tym przebiegu jedna próbka NPC Xardasa (`ZS_READ_BOOKSTAND_LOOP/R/(0) Ref:3`, `ZS_READ_BOOKSTAND`, `RTN_START_100`) nie wystarczała do wniosku o zmianie AI; późniejsze próbkowane przejście opisano w osobnej sekcji.

Na tym samym SHA `8D79A7F7` sekwencja handlu Orlana przeszła 23/23 w 55 243 ms. Sprzedaż jednego sztyletu została zatwierdzona (ekwipunek 1→0, złoto 0→1), a zakup jednej strzały również (zapas NPC 21→20, ekwipunek 0→1, złoto 1→0); `trade.transaction_confirmed` wskazało źródło `npc`, końcowy ekwipunek zawierał wyłącznie jedną strzałę, a follow-up `ping` potwierdził `world_ready:true`. Sekwencja użyła zwykłych operacji handlu/dialogu, bez bezpośredniej zmiany złota lub ekwipunku; nie zapisano gry. process ID (`[local testbed path]`) zweryfikowano i zamknięto; 60 istniejących plików zapisów zachowało SHA-256, bazowa DLL/config/System DLL/response zostały przywrócone, request/lock nie pozostały i końcowo było 0 procesów testbedu.

Na tym samym SHA `8D79A7F7` deklaratywna sekwencja runnera `equipment-change.pl.json` przeszła 7/7 kroków w 14 703 ms: odczyt ekwipunku i stanu początkowego, wyposażenie sztyletu (`instance_id:6760`), dobycie, schowanie, zdjęcie wyposażenia i końcowa asercja ekwipunku. Odczyty silnika potwierdziły każdą zmianę; dobycie i schowanie zwolniły input, `inventory_unequip` zwróciło `result_confirmed:true`. Końcowo gracz nadal miał jeden sztylet, `equipped_weapon` było puste, `weapon_drawn_estimate:false`, a follow-up `ping` potwierdził `world_ready:true`. Test zmieniał stan przez normalne komendy, nie zapisał gry. process ID (`[local testbed path]`) zweryfikowano i zamknięto; 60 plików zapisów pozostało bez zmian, bazowa DLL/config/System DLL/response zostały przywrócone, request/lock nie pozostały i końcowo było 0 procesów testbedu.

Na dokładnej DLL `8D79A7F7` przetestowano również naturalną ścieżkę touchplate’u `w2-v19` → movera `EVT_XARDAS_SECRET_01`. Bohater przeszedł bez teleportacji 18/18 waypointów (`target_reached`), łącznie 3 977,756 jednostki; po każdym odcinku input był zwolniony, HP wynosiło 40/40 i nie wykryto śmierci. Końcowe podejście przesunęło postać o 38,120 jednostki; odpowiedź `vob_interact` miała status `submitted`, więc sama nie była dowodem sukcesu. Późniejsze obserwacje potwierdziły `world.vob_interaction_confirmed`, `player_bound_to_mob:true`, zwolnienie inputu i zmianę touchplate’u z 0/0 na 1/1. Powiązany mover przeszedł z `closed`, keyframe 0, Y=5140,820 do `open`, keyframe 1, Y=5720,820 (+580); zarejestrowano cztery próbki ruchu i `world.mover_callback`. Potwierdza to ten konkretny normalny łańcuch interakcji, nie ogólną aktywację CodeMastera ani wszystkie klasy triggerów. Zapisów gry nie zmieniono; baseline przywrócono.

Na tej samej DLL i w osobnym przebiegu normalna interakcja z odblokowaną skrzynią `CHESTBIG` (`w2-v16`) zmieniła stan/target z 0/0 na 1/1. Event `world.vob_interaction_confirmed` zgłosił `player_bound_to_mob:true` oraz `input_released:true`. Test potwierdza interakcję z już odblokowanym obiektem; nie sprawdza zamka wymagającego klucza ani zawartości skrzyni. W tym przebiegu pierścień eventów (pojemność 32) zgłosił overflow i 8 utraconych wpisów.

Na exact SHA `8D79A7F7` wykonano też dwa niezależne, krótkie przebiegi `player_move` w slocie 10. Fallback `lateral_heading_forward` przesunął postać bocznie: `strafe_left` 49,991 jednostki (signed lateral −48,795; 15 klatek AI), a `strafe_right` 48,480 jednostki (signed lateral +47,698; 19 klatek AI). W obu kierunkach zgadzał się znak ruchu, `orientation_restored:true`, `input_released:true`, `world_matched:true`; HP pozostało 40/40, gracz żył, a końcowy `ping` przeszedł. To potwierdza używany fallback, nie natywne wejścia silnika `GAME_STRAFELEFT/RIGHT`, uniki bojowe ani omijanie przeszkód.

Test watchera w Gothicu na dokładnej DLL `8D79A7F7` uruchomił go przed wczytaniem własnego slotu 10. Raport zawierał 24 próbki: 14 `running`, 9 `window_not_responding` równolegle z `loading_or_transition_observed`, 11 poprawnych odpowiedzi probe, 10 pominiętych probe z powodu zajętej wymiany, 2 timeouty API i 1 `exit_observed`. Timeout o 00:41:06 (7 719 ms) wystąpił w próbce ładowania; `save_load` zakończył się potwierdzonym `save_status` po 22 424 ms, a późniejsze probe odpowiadały. Watcher prawidłowo raportował timeout API, a nie potwierdzone zawieszenie. Jego walidacja obserwacji procesu/ładowania zakończyła się `pass:true`.

Cały harness zakończył się później błędem, ponieważ po wczytaniu slotu `npc_search` nie znalazł żywego NPC; nie jest to wynik testu watchera ani awaria gry. Cleanup zachował wszystkie pliki zapisów i przywrócił baseline, ale po zakończeniu gry pozostał wygasły, anulowany `ping` watchera (`64d32528ae8342a4bb1e2300761d18c8`) bez blokady. Po potwierdzeniu braku procesu testbedu i watchera usunięto wyłącznie to żądanie i jego pasujący znacznik; starszy, niezwiązany znacznik anulowania pozostał nietknięty. Na tej podstawie poprawiono watcher: po potwierdzonym wyjściu procesu sprząta tylko własne wygasłe probe, zachowując obce żądania i blokady. Nowy test automatyczny procesu przechodzącego z timeoutu do `exit_observed` przeszedł wraz z pozostałymi kontrolami watchera.

Po poprawce wykonano drugi, ograniczony przebieg Gothica z aktualnym watcherem na tej samej DLL. Zebrano 8 próbek: 7 odpowiedzi probe zakończyło się powodzeniem, a proces zakończył się ze stanem `exit_observed`; watcher wyszedł kodem 0. `save_load` został jednak odrzucony przed zaobserwowaniem przejścia/ładowania, więc nie wystąpił timeout ani wiersz `loading_or_transition_observed`. Ten przebieg nie weryfikuje runtime nowego sprzątania timeoutu po wyjściu procesu. Przyczyny odrzucenia nie ustalono; współzawodnictwo o kanał pojedynczego żądania pozostaje hipotezą. Save’y pozostały niezmienione, baseline przywrócono, request/lock nie pozostały.

W kolejnym przebiegu, już z zapisywaniem odpowiedzi `save_load`, slot 10 został przyjęty (`ok:true`, `status:loading`) i `save_status` potwierdził zakończenie po 13 614 ms. Raport watchera zawierał 19 próbek: 10 `running`, 8 `loading_or_transition_observed` z `window_not_responding` i 1 `exit_observed`; uzyskano 8 poprawnych probe i pominięto 10 z powodu zajętej wymiany. Walidacja watchera zakończyła się `pass:true`. Nie wystąpił timeout własnego probe, więc cleanup po timeout/exit nadal nie został sprawdzony runtime. Stan gracza po load potwierdzał 40/40 HP i brak śmierci; końcowy `ping` harnessu nie przeszedł, lecz jego odpowiedź nie została zapisana i przyczyna pozostaje nieznana. Harness jako całość zakończył się błędem. process ID zweryfikowano i zamknięto po nieskutecznym normalnym zamknięciu/Alt+F4; save SHA i baseline przywrócono, request/lock nie pozostały, watcher zakończył się kodem 0.

Po skorygowaniu harnessu, aby ponawiał wyłącznie żądanie, które nie zostało zapisane z powodu istniejącego `client.lock`, pełny kontrolowany przebieg przeszedł na tej samej DLL. `save_load` slotu 10 został przyjęty; `save_status` potwierdził ukończenie po 13 146 ms, stan gracza po load miał 40/40 HP i był żywy, a końcowy `ping` przeszedł po jednej bezpiecznej próbie ponowienia spowodowanej blokadą watchera. Raport watchera: 18 wierszy — 10 `running`, 7 `loading_or_transition_observed` z `window_not_responding`, 1 `exit_observed`; 8 poprawnych probe, 8 `busy` oraz 1 `timeout_observed`. Timeout ping (`f74d1307abf74e34980af78d4b9c0a9e`) nie oznaczał potwierdzonego zawieszenia ani crashu. Po potwierdzonym wyjściu process ID watcher zwrócił `removed_owned_expired_probe` dla tego samego ID i usunął wyłącznie własny wygasły request oraz pasujący cancel marker. Walidacja watchera `pass:true`, exit kod 0; pełny harness zakończył się kodem 0. Wszystkie save SHA i pliki bazowe zachowano/przywrócono, request/lock nie pozostały, końcowa kontrola wykazała 0 procesów testbedu.

Testbed process ID (`[local testbed path]`) zamknięto po weryfikacji PID i ścieżki oraz nieudanym normalnym zamknięciu/Alt+F4. Wszystkie istniejące save zachowały SHA-256; bazowa Autorun DLL, konfiguracja, System DLL i response zostały przywrócone, request/lock nie pozostały, końcowa kontrola wykazała 0 procesów testbedu. Benchmarku tej DLL nie wykonano. Lokalna paczka v0.4.0 nadal nie została zbudowana/zweryfikowana dla tego SHA; istniejący ZIP zawiera starszą DLL `019F6C…`.

## C/D — próbkowane przejście AI NPC na buildzie 8D79A7F7 — 2026-12-05

Na dokładnej DLL `8D79A7F792BB88110648005D91E2AEECCDC7E31889F30CD242E5139E38F55EE1` pasywne próbki `npc_inspect` tego samego Xardasa (`w2-v2`, `NONE_100_XARDAS`) wykazały zmianę podstanu z `ZS_READ_BOOKSTAND_LOOP/R/(3) Ref:5` na `ZS_READ_BOOKSTAND_LOOP/R/(8) Ref:3`. Plugin wyemitował `world.npc_state_transition` (event ID 5, `capture_mode:result_observation`, `observation_method:npc_inspect_sampling`) oraz zgodny snapshot `world.npc_observed`. `current_action` i `next_action` pozostały `ZS_READ_BOOKSTAND`, rutyna `RTN_START_100`, faza 0, `state_id` 9692 i `perception_active_raw` 15. Potwierdza to zmianę podstanu zaobserwowaną między jawnymi odczytami; nie jest to ciągła historia AI ani dowód zmiany celu percepcji, kolejki działań, ruchu, dialogu lub walki.

W tym samym pasywnym przebiegu filtrowanie `world.trigger_observed` zwróciło wyłącznie żądany typ, a odczyt bez filtra zawierał również inne typy. Pierścień capacity 32 zgłosił overflow, zachował 32 zdarzenia i podał 11 utraconych wpisów. `trigger_search` znalazł 130 triggerów, wykonano 3 inspekcje; `vob_search` znalazł 2 movery, wykonano 1 inspekcję. Trasa została pominięta; nie aktywowano triggera ani movera.

Harness `npc-ai-transition-runtime-8D79A7F7-20261205-023641` zakończył się kodem 0; załadowano własny slot 10. process ID (`[local testbed path]`) zweryfikowano. Po teście wszystkie wcześniejsze save zachowały SHA-256, bazowa Autorun DLL, konfiguracja, System DLL i response zostały przywrócone, request/lock nie pozostały i kontrola wykazała 0 procesów testbedu. DLL i liczba 79 komend API nie zmieniły się; nie wykonano nowej kompilacji.

## Poprzednia kompilacja v0.4.0 — build C70A351C (nieopublikowana)

DLL x86 Release SHA-256 `C70A351C63415862D2A49F3C2438455B26F5BF1C3FE4FAE8CF363EF880374BA1` (kompilacja 2026-12-04 22:31). Kompilacja zakończyła się powodzeniem; ostrzeżenia pochodziły z zależności Union/Gothic API. Mock protokołu zakończył się kodem 0: 8/8 kontroli i 79/79 nazw komend.

W rzeczywistym Gothicu, na dokładnej DLL C70A351C, `npc_inspect` emitował snapshot `world.npc_observed`, a filtrowany odczyt zwrócił `world.npc_state_transition` w trybie `result_observation`, event ID 5. Zdarzenie porównało Xardasa `NONE_100_XARDAS`: `ZS_READ_BOOKSTAND_LOOP/R/(2) Ref:5`→`ZS_READ_BOOKSTAND_LOOP/R/(7) Ref:3`; akcja `ZS_READ_BOOKSTAND`, rutyna `RTN_START_100`, faza 0 i 15 aktywnych callbacków percepcji pozostały stałe. To potwierdza zmianę obserwowanego podstanu między jawnymi wywołaniami `npc_inspect`; nie jest to ciągła ani kompletna historia AI.

W tym samym przebiegu filtr `world.trigger_observed` zwrócił 3 rekordy. Ring capacity 32 zgłosił overflow, zachował 32 wpisy i podał 11 utraconych (ID 12–43); znaleziono 130 triggerów i 2 movery, wykonano 3 inspekcje triggerów oraz 1 movera. Trasa została pominięta, nie uruchamiano walki, transakcji ani triggera/movera. Slot 10 załadował się z potwierdzeniem po 18,809 ms.

Testbed process ID (`[local testbed path]`) został zamknięty po sprawdzeniu PID/ścieżki i nieudanym normalnym zamknięciu/Alt+F4. Przywrócenie DLL/config/response i weryfikacja hashy zapisów przeszły; request/lock nie pozostały, a kontrola końcowa wykazała 0 procesów testbedu. Benchmarku C70A351C nie wykonano. Lokalny ZIP z 2 grudnia (SHA `95F66127D3688618E283DBB949631D7053C43D413E57956DE7B68015673E8C9E`) zawiera DLL `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`, a nie C70A351C.

Pozostałe wyniki poniżej pochodzą z wcześniejszych DLL i nie są pełną regresją C70A351C.

## Poprzedni kandydat — build 4714A307 (nieopublikowany)

DLL x86 Release SHA-256 `4714A307FA208204845BC4672358E1AB3C30CEEDCD1685949034FE98CD36A435` (kompilacja 2026-12-04 22:08). Build zakończył się powodzeniem; mock protokołu zaliczył wszystkie 8 grup i routing 79/79 komend. Liczba komend API nie zmieniła się: 79.

W ukierunkowanym runtime na dokładnej DLL 4714A307 `npc_inspect` Xardasa włączył zapis `world.npc_observed`; odczyt filtrowany zwrócił jeden zgodny snapshot w trybie `result_observation` (event ID 3), z akcją `ZS_READ_BOOKSTAND`, 760/760 HP i 15 callbackami percepcji. To potwierdza zapis jawnego snapshotu, nie automatyczną historię zmian AI. W tym samym przebiegu filtr `world.trigger_observed` zwrócił 3 rekordy, a ring o pojemności 32 zgłosił overflow, zachował 32 wpisy i podał 9 utraconych; znaleziono 130 triggerów i 2 movery, z czego 3 triggery oraz 1 mover poddano pasywnej inspekcji. Trasa została pominięta; nie aktywowano triggera ani movera.

Slot testowy 10 wczytał się z `result_confirmed:true` po 19,334 ms. Testbed process ID (`[local testbed path]`) został zamknięty przez harness po nieskutecznym normalnym zamknięciu i Alt+F4, po sprawdzeniu PID i ścieżki. Przywrócenie bazowej DLL/config/response i weryfikacja hashy zapisów przeszły; request/lock nie pozostały, końcowa kontrola wykazała 0 procesów testbedu.

Benchmarku 4714A307 nie wykonano. Istnieje jedynie historyczne krótkie porównanie bezczynności w scenie intro: dwie próbki po 15,02 s dały 15,234 s CPU bez DLL i 15,188 s z pluginem (różnica 0,35 punktu procentowego, w granicach szumu); nie jest to pomiar aktualnej DLL ani aktywnych skanów. Lokalny ZIP z 2026-12-02 ma SHA-256 `95F66127D3688618E283DBB949631D7053C43D413E57956DE7B68015673E8C9E`, a zawarta w nim DLL ma SHA `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`; paczka nie zawiera 4714A307 i nie jest kandydatem do publikacji.

Pozostałe wyniki poniżej pochodzą z wcześniejszej DLL 6DAC53FE i nie są regresją na 4714A307.

## Poprzedni kandydat runtime v0.4.0 — build 6DAC53FE

DLL x86 Release SHA-256 `6DAC53FE96657F36CC925A85E73A580F418BCDEEF98B501CCADE824597BCE53C` (kompilacja 2026-12-04 16:01). API ma 79 nazw komend. Build przeszedł; wyniki mocków i testów klienta dotyczą automatycznej warstwy i nie dowodzą semantycznego działania wszystkich komend.

Runtime w izolowanym Gothicu na dokładnie 6DAC potwierdził: handel Orlana 23/23 ze sprzedażą i zakupem zatwierdzonymi przez silnik; drop/pickup 5/5; equip/draw/sheath/unequip 7/7; odblokowaną skrzynię 0/0→1/1; regresję ataku (owca 10→5 HP), anulowanie i timeout kontrolera z `input_released:true` oraz kolejnym pingiem. Trasa zewnętrzna osiągnęła 4/4 segmenty, a trasa wewnątrz wieży 18/18 segmentów bez teleportacji. Fallback boczny `lateral_heading_forward` przesunął gracza 212.278/212.021 jednostki w obu kierunkach. Dwa testy Xardasa wykazały zmianę podstanu tej samej czynności między próbkami (15 callbacków percepcji pozostawało zarejestrowanych). Zdarzenia: filtr i przepełnienie bufora 32 elementów. Touchplate normalnie zmienił 0/0→1/1, powiązany mover przeszedł `closed`→`open`, keyframe 0→1, a callback movera został zarejestrowany.

Ograniczenia: atak na tym SHA nie był próbą pokonania przeciwnika; pokonanie celu jest zaakceptowanym dowodem z historycznego builda. Parowanie i uniki pozostają eksperymentalne. Zamknięte drzwi odmówiły interakcji bez klucza; slot 9 nie zawierał `ITKE_XARDAS`, więc harness nie próbował otwierać zamkniętej skrzyni. Hook CodeMaster i pełna diagnostyka zdarzeń/NPC pozostają nieukończone. W runtime sprawdzono wykrycie utknięcia, ale wykrycie śmierci podczas trasy pozostaje potwierdzone wyłącznie automatycznie. Watcher podczas rzeczywistego `save_load` rozpoznał stan ładowania; osobny test odczytał historyczny Gothic2.RPT, a natywne strafe nadal nie zostało potwierdzone. Zgodność podstawowych poleceń v0.3.0 przeszła 7/7 kontroli runtime na 6DAC.

Po raporcie walidacja helpera trasy przeszła 4/4: śmierć wykryta przy zerowym oknie obserwacji, śmierć zwrócona przez nieudaną próbę ruchu, `movement_stalled` oraz zdrowa trasa. Przypadki śmierci i utknięcia są fixture’ami automatycznymi. Dodatkowy test Gothica na 6DAC skierowany do punktu oddalonego o 254.951 jednostki zakończył `player_walk_to` wynikiem `movement_stalled` po przesunięciu 52.214 jednostki; `input_released:true`, HP 40/40, gracz żył, a kolejny ping przeszedł. To potwierdza wykrycie utknięcia i zwolnienie sterowania w tej geometrii, nie obejście przeszkody. Pasywny test C wykazał zmianę podstanu Xardasa `(0) Ref:3`→`(9) Ref:3` w 9,5 s przy stałym `ZS_READ_BOOKSTAND` i stabilnych 15 callbackach; powtórka z regresją v0.3.0 wykazała `(14) Ref:3`→`(18) Ref:3`. Wszystkie 7 kontroli kompatybilności przeszło na 6DAC. Próba slotu 9 potwierdziła poprawne wczytanie, `inventory_list.total=0`, Xardasa 760/760 HP i 15 callbacków; trasa została pominięta, nie wysłano interakcji, filtr zdarzeń zwrócił 3 rekordy, a ring 32 zgłosił overflow i 44 utracone wpisy. Wszystkie save SHA i pliki bazowe zachowano, procesy testbedu zamknięto.

Po dodaniu jawnej obsługi `error_code=player_dead` walidacja helpera trasy przeszła 5/5: śmierć po nominalnym osiągnięciu, `player_unavailable` z HP 0, bezpośrednia odpowiedź `player_dead`, utknięcie i zdrowa trasa. W przypadku bezpośredniej odpowiedzi raport ma `status=FAILED`, `player_died:true`, `all_waypoints_reached:false` oraz `input_released:true`. To test mock/helpera; nie potwierdza wykrywania śmierci w runtime Gothica.

Watcher uruchomiony przed rzeczywistym wczytaniem slotu 10 zarejestrował 14 próbek `loading_or_transition_observed`; w tych próbkach Windows zgłaszał `window_not_responding`. Sam sygnał okna nie jest dowodem zawieszenia: `save_load` zakończył się z `result_confirmed:true` po 20,112 ms, a proces później dał `exit_observed`. Watcher zebrał 73 próbki `running`; pełny raport ma 89 wierszy. Nie wykonano równoległego API probe, by nie konkurować o wymianę jednego żądania. W tej sesji nie było zSpy; osobny test na bieżącym SHA odczytał istniejący Gothic2.RPT i zgłosił historyczne possible_error, bez przypisywania wpisów bieżącej sesji. Test automatyczny watchera przechodzi teraz 8/8 grup, w tym rozróżnienie odpowiedzi `save_status` z trwającym `save_load` od timeoutu API.

## H — rzeczywisty zewnętrzny LogPath

Podczas osobnej aktywnej sesji testbedu watcher obserwował responsywny proces z pluginem 0.4.0 i odczytał istniejący Gothic2.RPT. Zwrócił osiem possible_error wpisów z historycznych nagłówków UNHANDLED EXCEPTION. Raport pochodził z 27 listopada, a jego SHA pozostała niezmieniona; te wpisy nie opisują błędu w sesji DLL 6DAC. Potwierdza to odczyt i klasyfikację zewnętrznego pliku. Bieżącego strumienia zSpy ani nowego wpisu logu gry podczas działania nie testowano. Osobny test automatyczny watchera na syntetycznym procesie sprawdził wielokrotne próbkowanie: dopisaną w trakcie obserwacji linię `ERROR` wykryto dokładnie raz, bez zgłaszania neutralnej wcześniejszej linii. To test inkrementalnego odczytu helpera, nie runtime logu Gothica.

## I — anulowanie ruchu bocznego na bieżącej DLL

Na dokładnej DLL `6DAC53FE96657F36CC925A85E73A580F418BCDEEF98B501CCADE824597BCE53C` test w slocie 10 anulował `player_move` `strafe_left` po 509 ms i 145,325 jednostki ruchu. Odpowiedź zawierała `reason=cancelled`, 33 klatki AI/wejścia, `input_released:true`, `orientation_restored:true` i `world_matched:true`; bohater pozostał żywy i 40/40 HP, heading dot wyniósł 0,99999998, a kolejny ping przeszedł. Działała metoda `lateral_heading_forward`. To potwierdza anulowanie fallbacku na tej DLL; natywne `GAME_STRAFELEFT/RIGHT`, omijanie przeszkód i unik bojowy nadal nie są potwierdzone. Bazowa DLL, konfiguracja i System DLL wróciły do zapisanych SHA; 60 ścieżek zapisów pozostało bez zmian, a request/lock i procesy testbedu nie pozostały.

Nie wykonano porównywalnego benchmarku. Paczka instalacyjna v0.4.0 nie została zbudowana/zweryfikowana względem 6DAC; kandydat pozostaje lokalny i nie jest gotowy do publikacji.

## Historyczny kandydat v0.4.0 — build BB2CC3D6 (nieopublikowany)

Historyczna DLL x86 Release miała SHA-256 `BB2CC3D65EAC60E575514672674DACB71D0A265BB50C348FC13C201571E6029C`. Build przeszedł (kod 0); mock routingu zaliczył 79/79 komend, walidacja sekwencji 13/13, a logika route helpera 3/3. To wyniki kompilacji i testów automatycznych, nie dowód runtime dla wszystkich komend.

Runtime w izolowanym slocie 10 potwierdził `npc_inspect` i nowe pola `perception` dla żywego Xardasa (760/760 HP): `active_raw:15`, 15 zarejestrowanych callbacków oraz surowe identyfikatory funkcji. Dwa snapshoty oddalone o 4,011 ms pokazały `active_time_raw` 158→169, `action_elapsed` +4,011 ms i przejście `ZS_READ_BOOKSTAND_LOOP` z `Ref:3` do `Ref:4`, przy niezmienionym `ZS_READ_BOOKSTAND`. To obserwacja jednego NPC podczas czytania, nie test percepcji/walki/dialogu ani ogólna diagnoza przyczyn AI.

Na tym samym SHA `trigger_search` znalazł 130 obiektów; pasywne inspekcje dały 3 `trigger_inspect` i 1 `mover_inspect` z 2 znalezionych moverów. Filtr `world.trigger_observed` zwrócił tylko pasujące rekordy, a ring o pojemności 32 po 33 kolejnych inspekcjach zgłosił `overflow:true`, `dropped_total:7` i zachował 32 wpisy. Niczego nie aktywowano.

Watcher na tym buildzie zapisał 7 próbek `running` (`responding:true`), 7 poprawnych pingów pluginu 0.4.0 ze światem gotowym (212–1,206 ms) oraz jeden `exit_observed` dla testbed process ID; sam watcher zakończył kodem 0. Nie testowano jeszcze load-vs-hang ani czytania zewnętrznych logów. Telemetria tej sesji nie jest benchmarkiem. Cleanup PASS: zapisy bez zmian, baseline DLL/config/System DLL i response przywrócone, brak request/lock i procesów testbedu.

Pełna trasa i transakcje handlowe poniżej dotyczą poprzedniej DLL `0827D7B3`, nie bieżącego SHA `BB2CC3D6`. Paczka instalacyjna v0.4.0 nie została zaktualizowana ani zweryfikowana względem `BB2CC3D6`; kandydat pozostaje lokalny i nie jest gotowy do publikacji.

## Poprzedni kandydat v0.4.0 — build 0827D7B3

DLL x86 Release miała SHA-256 `0827D7B32428A82970F20921CA650A45B25C184434A9D0FAE6D4B136F658E0F0`; runtime zgłosił plugin `0.4.0`, protokół 1. Na tym buildzie potwierdzono dialog Orlana, sekwencję sprzedaży/commitu i zakupu/anulowania w 22/22 krokach, a także odczyt spakowanego ekwipunku przez `UnpackAllItems`.

W izolowanym slocie 10 route helper wykonał bez teleportacji podejście do `NW_XARDAS_TOWER_04`, a następnie odcinki do `_03`, `_02` i `NW_XARDAS_TOWER_PATH_01`: 4/4 `target_reached`, `input_released:true`, 3492.605 jednostki łącznie, HP 40→40. Po każdym odcinku helper wykonał obowiązkowy `player_state`; runtime nie wykrył śmierci, spadku HP ani wroga. Osobna walidacja logiki raportu trasy symulowała śmierć po osiągnięciu punktu i w odpowiedzi ruchu (3/3 testy); nie doprowadzano celowo do śmierci w Gothicu.

Na tym buildzie `trigger_search` znalazł 130 obiektów; pasywne inspekcje triggerów/movera wygenerowały zdarzenia filtrowane po `type`. Filtr `world.trigger_observed` zwrócił 3 właściwe wpisy, podczas gdy odczyt bez filtra zawierał również `runtime.initialized` i `world.mover_observed`. Po 33 kolejnych inspekcjach bufor o pojemności 32 zgłosił `overflow:true`, `dropped_total:7` i zachował 32 wpisy. Nie aktywowano triggera ani movera; ich skutki i historia aktywacji pozostają niepotwierdzone.

Dodatkowy test runtime na tym samym SHA (izolowany slot 10, PID Gothica 10344) znalazł żywego `NONE_100_XARDAS` (760/760 HP). `npc_inspect` zwrócił aktywną rutynę `RTN_START_100`, bieżące/następne działanie `ZS_READ_BOOKSTAND` i stan `ZS_READ_BOOKSTAND_LOOP`; to potwierdza dostępność diagnostycznych pól dla jednej migawki, nie zmianę AI w czasie. Watcher potwierdził 5 próbek stanu `running`, 4 odpowiedzi `ping` (229–411 ms) dla pluginu 0.4.0 ze światem gotowym oraz 1 `exit_observed` dla wybranego PID i ścieżki. Wszystkie próbki miały `responding:true`. Nie testowano jeszcze rozpoznawania ładowania/zawieszenia ani analizy logów. Telemetria pamięci w tej krótkiej sesji wynosiła około 465 MB working set i 476 MB private bytes; nie jest to porównywalny benchmark ani pomiar narzutu pluginu.

Mock protokołu zaliczył routing 79/79 komend, a walidacja sekwencji 13/13. Są to dowody automatyczne, odrębne od powyższych testów runtime. Kandydat oraz zmieniony skrypt route helper pozostają lokalne; nie opublikowano wydania. Po testach przywrócono bazową DLL/config/System DLL; wcześniejsze pliki zapisów pozostały niezmienione, request/lock nie pozostały i żaden proces testbedu nie działa.

## Historyczny kandydat v0.4.0 — build B9F0E1E9

Historyczna DLL x86 miała SHA-256 `B9F0E1E9978D3051921331CD09F3989BA48158630BD1DEBDF3A1878FF92DBC96`. W izolowanym Gothicu kontroler wykonał 1 atak i 1 próbę bloku; Goblin i gracz trafili się wzajemnie po 5 HP (20→15, 40→35). Później zarejestrowano 51 klatek isDefending/PARADE, ale obrażenie Goblina rozstrzygnęło się przy victim_defending_at_resolution:false. Kontroler zakończył po 4,100 ms z max_attack_attempts; input_released:true, kolejny ping działał. Redukcja obrażeń i pokonanie celu nie są potwierdzone na tym SHA.

Test mock na źródle zaliczył routing 79/79 nazw komend, wybrane pola payloadu i typy JSON, potwierdzenie slota, deadline oraz anulowanie; nie jest to semantyczne wykonanie komend w silniku. Po tamtych zmianach hooka testu mock nie powtarzano.

Lokalny ZIP v0.4.0 zawierał wówczas DLL `019F6C38` i nie odpowiadał kandydatowi `B9F0E1E9`. Kandydat pozostał lokalny; nie było taga ani paczki publicznej. Testbed przywrócono do bazowej DLL i konfiguracji, zapisy pozostały bez zmian i procesów testbedu nie pozostawiono.

## Historyczny kandydat v0.4.0 — build 019F6C38

Wcześniejsza DLL kandydata Windows x86 miała SHA-256 `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`. Ta sekcja opisuje testy na historycznym buildzie 019F6C38; nie przedstawia bieżącego kandydata 57514702.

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
- Nie testowano zmiany świata podczas aktywnego ruchu ani konfliktów z innymi pluginami. Brak porównywalnego benchmarku finalnej DLL; dane pomiarowe wcześniejszej kompilacji opisano w [dzienniku zmian](../../../CHANGELOG.md).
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

Kopia uruchomieniowa Gothic II jest wykluczona z repozytorium regułą repository ignore rule w katalogu głównym. Pliki gry pozostają lokalnie i nie są częścią publicznych źródeł ani paczki wydania.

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
## Moduł A — combat_dodge na buildzie 46A467 (2026-12-03)

- Kandydat DLL x86: SHA-256 46A4678477FCF5799E9B244308143EE0E0CBF647537E15FDA47EEACDB78117B9. Test w izolowanym Gothicu, world NEWWORLD, własny slot 10 potwierdzony przez standardowe menu.
- combat_dodge wysłał GAME_DOWN, a hook AI przetworzył jedną klatkę i zwolnił wejście. W krótkim oknie po przetworzeniu pozycja zmieniła się o 3.501811 jednostki; movement_observed:true, player_damage_since_submission:false, effect_confirmed:true.
- Ten wynik potwierdza ruch wstecz. Nie potwierdza uniknięcia konkretnego ataku: przy wysłaniu nie obserwowano attack-like fight move. OnDamage Goblina (fight_move_id 13) za 5 HP zarejestrowano 2,330 ms później, gracz 40→35 HP, victim_defending_at_resolution:false.
- Testbed przywrócono do zweryfikowanej bazowej DLL i konfiguracji. Wszystkie 66 plików zapisów pozostały bez zmian; nie pozostał proces testbedu.

## Moduł A — combat_engage na buildzie 46A467 (2026-12-03)

- Test wykonano w izolowanym Gothicu w NEWWORLD po standardowym wczytaniu własnego slotu 10; sztylet był wyposażony i dobyty. DLL kandydata: SHA-256 `46A4678477FCF5799E9B244308143EE0E0CBF647537E15FDA47EEACDB78117B9`.
- Pierwszy ograniczony przebieg (45 s, maks. 20 ataków, minimalne HP gracza 25) zakończył się po 19 751 ms z `reason=minimum_player_health_reached`: 15 prób ataku, 3 trafienia potwierdzone przez `oCNpc::OnDamage`, Goblin 20→5 HP, gracz 40→25 HP, `input_released:true`. Pięć prób bloku wysłało łącznie 35 wiadomości; stan `isDefending` zaobserwowano pięć razy, lecz wszystkie rozstrzygnięte trafienia miały `victim_defending_at_resolution:false`. Po zakończeniu kontrolera odnotowano jeszcze 5 HP obrażeń (25→20).
- W kolejnym przebiegu (45 s, maks. 24 ataki, próg gracza 15 HP) `combat_engage` pokonał `YGOBBO_GREEN` w 3 602 ms: 3/3 prób zakończyły się trafieniem, HP celu spadło 20→15→10→0 (ostatnie trafienie zadało 10 HP), `dead:true`, `reason=target_dead`, `input_released:true`. Gracz zachował 40/40 HP i nie otrzymał obrażeń. W tej walce nie podjęto próby bloku.
- Wynik potwierdza pokonanie Goblina w tej sytuacji, ale dwa przebiegi na tym samym buildzie pokazały różny wynik starcia. Skuteczność bloku i uniknięcie konkretnego ciosu pozostają niepotwierdzone.
- Testbed przywrócono do zweryfikowanej bazowej DLL i konfiguracji. Wszystkie 66 plików zapisów pozostały bez zmian; żaden proces testbedu nie pozostał aktywny.

## Moduł A — oczekiwanie na odzyskanie w `combat_engage` na buildzie 1108FAC1 (2026-12-03)

- Kandydat x86 SHA-256 `1108FAC1AFFC1E4D6256C6BB3D155C4093599354ACE3C0AF6D70403AB3A53F0A`; izolowany Gothic w NEWWORLD; własny slot 10 wczytany przez standardowe menu (`result_confirmed:true`), sztylet wyposażony i dobyty. `BeamTo` przemieścił postać o 1203.426 jednostki wyłącznie w ramach przygotowania przed walką.
- `combat_engage` zakończył się `completed/target_dead` po 10 198 ms i 118 klatkach AI. `YGOBBO_GREEN` w2-v3 zginął po czterech potwierdzonych trafieniach po 5 HP (20→15→10→5→0) w sześciu próbach. Gracz pozostał przy 40/40 HP, nie otrzymał obrażeń, a `input_released:true`.
- W 20 próbkach statusu kontroler zgłosił `waiting_for_player_recovery` trzy razy; później wrócił do podejścia i ataków. To runtime potwierdza, że guard wstrzymał próbę podczas animacji walki i pozwolił na kontynuację po odzyskaniu.
- Wysłano jedną próbę bloku, siedem wiadomości parowania i raz zaobserwowano obronę. Ponieważ nie było obrażeń gracza, skuteczność bloku nie jest ustalona. Nie testowano w tej próbie uniku ani obrażeń po zakończeniu kontrolera.
- Testbed przywrócono do bazowych hashy DLL/config/System DLL. Wszystkie 66 plików zapisów pozostały bez zmian, procesów testbedu nie było.

## Moduł A — pokonanie celu i próby obrony na historycznym buildzie 50550C81 (2026-12-03)

- DLL x86 SHA-256 `50550C81BC341B2C195ABEF96BC17F487B6A18EA36CDAF964DF173225401CD9A`; odizolowany testbed, własny slot 10. `combat_engage` zakończył się `target_dead` po 6 991 ms i 100 klatkach AI: cztery potwierdzone trafienia w czterech próbach, HP celu 20→0. Gracz pozostał przy 40/40 HP, nie otrzymał obrażeń, a `input_released:true`. `waiting_for_player_recovery` wystąpił w 1/15 próbek statusu.
- W powtarzanym oknie bloku wysłano 23 wiadomości `EV_PARADE` przez 2,5 s. Dwa trafienia przeciwnika obniżyły HP gracza 40→30; oba miały `victim_defending_at_resolution:false`, a stan obrony nie został zaobserwowany. Próby uzbrojone zakończyły się przed potwierdzonym wysłaniem bloku. Skuteczna redukcja obrażeń nie jest potwierdzona.
- Zapisów gry nie utworzono ani nie zmieniono. Testbed przywrócono do bazowych DLL i konfiguracji; wszystkie 66 zapisów zachowały SHA-256, pliki żądania i blokady usunięto, a procesów testbedu nie pozostało.

## Moduł A — bezpośredni `combat_block` na poprzednim buildzie D3941B21 (2026-12-03)

- DLL x86 SHA-256 `D3941B2185BA579F1030182818B29ECDE5D1BB2A31027BC274161C853EB92EBF`; izolowany Gothic w NEWWORLD, własny slot 10 wczytany przez standardowe menu, sztylet wyposażony i dobyty. Przygotowawcze `BeamTo` przemieściło postać o 1332,455 jednostki przed walką; podczas walki nie użyto teleportu.
- `combat_engage` z `stop_condition:first_hit` zakończył się `completed/first_hit`: 1 próba, 1 potwierdzone trafienie, 419 ms, cel `YGOBBO_GREEN` 20→5 HP (15 HP utraty), gracz 40/40 HP, `input_released:true`.
- Po kontrataku Goblina gracz miał 35/40 HP. Obserwator odczytał ruch celu 12 (`PREHIT`) przy odległości 131,316 jednostki i wysłał `combat_block`. Odpowiedź początkowa miała `status:"submitted"`, `input:25` (`GAME_PARADE`); wynik `combat_state.last_action` potwierdził `status:"input_processed"`, 4 klatki AI, `player_defending_observed:false`, brak zmiany HP w oknie akcji i `input_released:true`.
- Następne zdarzenie `oCNpc::OnDamage` potwierdziło trafienie Goblina za 5 HP (35→30), `attacker_fight_move_id:13` i `victim_defending_at_resolution:false`. Test potwierdza obsługę wejścia i jego zwolnienie, nie skuteczność bloku. `ping` po akcji działał; `events_read` zwrócił 13 zdarzeń.
- Dowody: `local evidence directory (excluded from package)`. process ID (`[local testbed path]`) zamknięto po nieskutecznych próbach normalnego zamknięcia oraz kierowanego Alt+F4, po sprawdzeniu PID i ścieżki. Testbed przywrócono do bazowej Autorun DLL `3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`, config `A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C` i System DLL `C8FD0166E418CF7BFC3058CD52D2C4008C48553932B3EC55B3696BBB6685C7FA`; wszystkie 66 zapisów bez zmian, request/lock brak, procesów testbedu 0.

## Moduł A — uzbrojony auto-blok na buildzie 5AD6FBB1 (2026-12-03)

- DLL x86 SHA-256 `5AD6FBB1946162DE396E2F143547D0748CE8164DC27861B57BF3F6E3ACE692EC`; izolowany Gothic w NEWWORLD, własny slot 10, sztylet wyposażony i dobyty. `BeamTo` przemieściło postać o 1 331,811 jednostki wyłącznie w ramach przygotowania przed walką.
- Zmiana kolejności limitu została sprawdzona z `max_attack_attempts:1`: kontroler nie zakończył się bezpośrednio po wysłaniu ataku. Wykonał 1 próbę i 1 potwierdzone trafienie, Goblin 20→15 HP (5 HP straty), gracz 40/40 HP. Zakończył się po 4 836 ms z `reason:max_attack_attempts` i `input_released:true`.
- Auto-guard wysłał 25 wiadomości `oCMsgAttack::EV_PARADE` w oknie 2,5 s; `isDefending` i ruch `PARADE` zaobserwowano przez 160 klatek. W czasie guarda Goblin nie zadał obrażeń, dlatego redukcja obrażeń nie została potwierdzona.
- `ping` po walce zwrócił powodzenie. process ID (`[local testbed path]`) zamknięto po weryfikacji PID i ścieżki. DLL Autorun, konfiguracja i System DLL przywrócono do zweryfikowanych hashy bazowych; wszystkie 66 zapisów bez zmian, request/lock brak, procesów testbedu 0. Dowody: `local evidence directory (excluded from package)`.

## Moduł A — historyczny auto-blok na buildzie 57514702 (2026-12-03)

- DLL x86 SHA-256 57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C; izolowany Gothic, własny slot testowy, sztylet wyposażony i dobyty. Teleport BeamTo użyto wyłącznie do przygotowania pozycji przed walką.
- Próbka PREHIT najpierw była poza progiem guarda: dystans 160,979 wobec limitu 160. Przy kolejnym odczycie hooka before_engine_ai dystans wynosił 148,414; wtedy kontroler wysłał oCMsgAttack::EV_PARADE, 126 ms po pierwszej próbce i przed przejściem celu do kolejnego fight move.
- Kontroler wysłał 11 wiadomości. isDefending/PARADE zaobserwowano przez 177 klatek. Gracz pozostał przy 40/40 HP, a Goblin przy 20/20; nie było zdarzenia obrażeń w czasie guarda. Wynik: 1 próba ataku, 0 trafień gracza, reason:max_attack_attempts, 4 648 ms, input_released:true; kolejny ping działał. To potwierdza wczesne wysłanie i stan obrony, nie redukcję obrażeń.
- Testbed przywrócono do bazowych DLL i konfiguracji; wszystkie 66 plików zapisów bez zmian i procesów testbedu 0. Pokonania celu na buildzie 57514702 nie potwierdzono.

## Moduł E — naturalny test touchplate’u i movera na dokładnej DLL B3F2EEF0 (2026-12-05)

- Harness `Invoke-TouchplateMoverCompletionRuntime-B3F2EEF0.ps1 -SkipRoute -SkipChestInteraction` zakończył się kodem 0. Użyto izolowanego testbedu, własnego slotu 10 i DLL x86 Release o SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`.
- Oddzielny route probe był pominięty, ale test triggera wykonał rzeczywiste przejście bez teleportacji: plan WayNet zawierał 23 waypointy, a bohater fizycznie osiągnął 23/23 przez `player_walk_to` od `NW_XARDAS_TOWER_04` do `NW_XARDAS_TOWER_IN1_32`. Suma `distance_moved` tych odcinków wyniosła 8 860,674 jednostki w 29 494 ms; każdy zgłosił `target_reached` i `input_released:true`. HP pozostało 40/40, postać żyła. Końcowe podejście do switcha przesunęło ją o 45,088 jednostki i również zwolniło sterowanie.
- Switch touchplate `w2-v19`, powiązany przez rozwiązany cel `EVT_XARDAS_SECRET_01`, zmienił stan 0→1. Początkowa odpowiedź `vob_interact` miała `status:"submitted"` i `result_confirmed:false`, więc sukcesu nie wywnioskowano z samej odpowiedzi. Późniejsze `world.vob_interaction_confirmed` powiązało identyfikator interakcji, potwierdziło `player_bound_to_mob:true` oraz `input_released:true`; końcowy odczyt switcha potwierdził zmianę stanu.
- Powiązany mover `EVT_XARDAS_SECRET_01` przeszedł z `closed`, keyframe 0, Y=5 140,820 do `open`, keyframe 1, Y=5 720,820 (+580). Zaobserwowano trzy próbki `opening` i końcową próbkę `open`; odnotowano jeden callback movera, a harness zakończył z `confirmed:true`, `reason=touchplate_mover_final_state_confirmed`.
- W tym przebiegu ring zdarzeń o pojemności 32 zgłosił overflow i 54 utracone wpisy. Trzy inspekcje wyemitowały filtrowalne `world.trigger_observed`. Nie aktywowano CodeMastera. Chest setup był jawnie pominięty (`-SkipChestInteraction`); osobna interakcja ze skrzynią nie została w tym runie przetestowana.
- Proces gry process ID (`[local testbed path]`) i harness process ID zostały zapisane w lokalnym logu; po weryfikacji PID i ścieżki procesy zamknięto. Wszystkie istniejące zapisy zachowały SHA-256; bazowa Autorun DLL, konfiguracja, System DLL i response zostały przywrócone. Request/lock nie pozostały, końcowa liczba procesów testbedu: 0. Dowody lokalne: `local evidence directory (excluded from package)`.

## Moduł B — interakcja ze skrzynią w2-v16 na dokładnej DLL B3F2EEF0 (2026-12-05)

- Harness `Invoke-WorldInteractionRuntime-B3F2EEF0.ps1 -SkipRoute` zakończył się kodem 0. Użyto własnego slotu 10 w izolowanym Gothicu oraz DLL x86 Release SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`.
- Diagnostyka odróżniła zamknięty chest `w2-v15` (`locked:true`, wymagany `ITKE_XARDAS`, którego nie było w ekwipunku) od dostępnego, niezablokowanego `w2-v16`. Harness nie wysłał interakcji do obiektu zablokowanego; jako bezpieczny fallback wybrał `w2-v16`, początkowo state/target 0/0, `locked:false`, `player_can_open_estimate:true`.
- Do przygotowania użyto `player_teleport` (`oCNpc::BeamTo`) o rzeczywistym przesunięciu 4 849,566 jednostki przed właściwą interakcją. Następnie `player_walk_to` przesunęło gracza z `[30259.428,4351.153,-14765.160]` do `[30116.996,4345.695,-14807.963]`: `distance_moved=148.824`, `reason=target_reached`, `target_reached:true`, `input_released:true`, HP 40/40. Teleport nie był używany podczas samej interakcji.
- Odpowiedź `vob_interact` dla `w2-v16` miała `status:"submitted"` i `result_confirmed:false`. Późniejsze zdarzenie `world.vob_interaction_confirmed` potwierdziło rzeczywiste użycie `GAME_ACTION`; końcowe `mob_inspect` i `lock_state` wykazały state/target 1/1 i `locked:false`. Zatem dowodem jest obserwowany stan końcowy, nie odpowiedź `submitted`.
- Po teście wszystkie 60 istniejących plików zapisów zachowały SHA-256; nie zapisano gry. Bazowa Autorun DLL, konfiguracja, System DLL i response zostały przywrócone. Proces gry process ID (`[local testbed path]`) i harness process ID zarejestrowano po ścieżkach i zamknięto; request/lock nie pozostały, procesów testbedu 0. Zamknięty chest `w2-v15` nadal nie został otwarty. Lokalny artefakt: `local evidence directory (excluded from package)`.
- Uzgodniono lokalną niespójność w `locked-chest-selection.json`: surowy plik wskazywał `target_vob_id=w2-v16`, ale pole `lock` nadal opisywało `w2-v15`, a flaga fallbacku była błędna. Surowych wyników nie nadpisano; `selection-reconciliation.json` podaje prawidłowe powiązanie z inspekcją początkową, eventem i inspekcją końcową. Generator lokalnego harnessu poprawiono.

## Moduł H — watcher podczas wczytywania i cykl życia na dokładnej DLL B3F2EEF0 (2026-12-05)

- W izolowanym Gothicu, na własnym slocie testowym 10 i DLL x86 Release SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`, `save_load` został przyjęty, a `save_status` potwierdził `status:completed`, `result_confirmed:true`, slot 10 i `world_ready:true`. Czas operacji zapisany przez plugin: 17 558 ms; gracz po wczytaniu miał 40/40 HP i żył.
- Watcher zapisał 23 wiersze: 11 `running`, 11 `window_not_responding` podczas obciążenia przejściem oraz `exit_observed` dla wybranego procesu. `loading_or_transition_observed` wystąpiło 12 razy. Raport odnotował 7 poprawnych odpowiedzi probe, 13 prób pominiętych jako `busy`, jedną `response_error` i jeden timeout API. Timeout jest rozróżniony od awarii procesu; późniejsze odpowiedzi potwierdziły odzyskanie API.
- Po potwierdzonym wyjściu watcher usunął wyłącznie własny, wygasły request `ping` (`removed_owned_expired_probe`) i odpowiadający mu cancel marker. Proces watcher zakończył się kodem 0; harness zakończył się kodem 0. Nie jest to dowód, że każda sonda podczas ładowania odpowie przed krótkim terminem.
- Obserwacje procesu podczas tej sesji (nie benchmark): maks. working set 480 391 168 B, private bytes 482 222 080 B, 44 942 uchwyty i CPU time 24,8125 s. Nie wykonano porównawczego benchmarku wydajności dla B3.
- Wszystkie 60 istniejących zapisów zachowały SHA-256; bazowa DLL, konfiguracja i System DLL zostały odtworzone. Domyślny wygasły request pozostał nietknięty; nowy kanał testowy nie miał końcowego request ani lock. Po teście nie pozostał proces testbedu. Test potwierdza load/watch/exit-cleanup na B3, ale logi gry nie były podłączone.

## Moduły G/I — anulowany ruch boczny na dokładnej DLL B3F2EEF0 (2026-12-05)

- Izolowany Gothic, własny slot 10; `save_load` zakończył się z `result_confirmed:true`, `world_ready:true`. Test użył aktualnej DLL x86 Release SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`; kod DLL nie zmienił się.
- Dwie komendy `player_move` z ruchem bocznym anulowano po 750 ms. `strafe_left`: `error_code:cancelled`, metoda `lateral_heading_forward`, `distance_moved=244.197`, projekcja na początkową oś `orientation.right` = −244.076. `strafe_right`: `error_code:cancelled`, `distance_moved=188.806`, projekcja = +188.760. Przeliczone długości wektorów zgadzają się z wartościami API z różnicą poniżej 0,00001.
- Obie odpowiedzi miały `input_released:true` i `orientation_restored:true`; postać pozostała żywa, a późniejszy `ping` przeszedł. To potwierdza ruch boczny fallbackiem oraz anulowanie/zwolnienie sterowania w krótkich operacjach na B3. Nie potwierdza natywnego wejścia strafe silnika, zachowania po długim ruchu ani przechodniości dowolnej trasy.
- Harness zakończył się kodem 0. Zapisane wcześniej sloty zachowały SHA-256, bazowa Autorun DLL/config/System DLL zostały odtworzone, alternatywny kanał testowy nie miał request/lock, a po teście nie pozostał proces testbedu. Nie powstała nowa kompilacja ani komenda API; liczba nadal wynosi 79. Brak benchmarku porównawczego.

## Moduły B/G/I — ograniczona próba zamkniętej skrzyni bez klucza na dokładnej DLL B3F2EEF0 (2026-12-05)

- Własny slot 10, izolowany testbed, DLL x86 Release SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`. Wybrano `w2-v15`, wizual `CHESTBIG_NW_NORMAL_LOCKED.MDS`; `lock_state` wykazał `locked:true`, wymagany klucz `ITKE_XARDAS`, brak klucza oraz brak lockpicków w ekwipunku. Przed interakcją chest miał state/target 0/0.
- W przebiegu kanału D próba podejścia do bezpiecznego punktu przed skrzynią zakończyła się `player_walk_to: movement_stalled` po 2 639 ms: `distance_moved=35.800`, `target_distance=43.853`, `target_reached:false`, `input_released:true`, `orientation_restored:true`; gracz zachował 40/40 HP. Późniejszy `player_state` różnił się od `end_position` odpowiedzi kontrolera o około 63 jednostki, a odległość od skrzyni wróciła do 205.944. Przyczyna tej rozbieżności nie jest ustalona.
- `vob_interact` zwróciło `interaction_unavailable` („engine rejected interaction with this mob”). Chest pozostał zamknięty, state/target 0/0; nie odnotowano eventu potwierdzonej ani niepotwierdzonej interakcji; gracz pozostał żywy z 40/40 HP. To jest dowód bezpiecznego odrzucenia próby i zwolnienia inputu, ale nie zalicza pełnego testu ścieżki „brak klucza”: ruch nie dotarł do punktu docelowego, a błąd silnika nie podaje przyczyny odmowy.
- Dwie wcześniejsze iteracje tego samego harnessu również nie zostały zaliczone jako pozytywny test: przy odległości 205.511 silnik zwrócił ten sam ogólny błąd; przy marszu wprost do środka skrzyni zgłoszono `movement_stalled`, a stan końcowy gracza nie zgadzał się z pozycją końcową w odpowiedzi ruchu. Lokalny predykat harnessu został zaostrzony, aby te przypadki nie przechodziły jako PASS.
- Proces testbedu i harnessu zostały zarejestrowane z PID/ścieżkami i zamknięte. Baseline DLL/config/System DLL przywrócono, wszystkie istniejące save’y zachowały SHA-256, kanał D nie miał request/lock, historyczny request domyślnego kanału pozostawiono bez zmian; po teście nie pozostał proces testbedu. Dowody lokalne: `local evidence directory (excluded from package)`.
- Kandydat DLL i API nie zmieniły się: B3F2EEF0, 79 komend. Próba nie potwierdziła benchmarku ani udanej interakcji z zamkniętym zamkiem; wcześniejszy test legalnej interakcji z odblokowaną skrzynią pozostaje osobnym dowodem.

## Moduły B/G/I — stabilizacja `player_walk_to` i zamknięta skrzynia bez klucza na dokładnej DLL B0C969C5 (2026-12-05)

- Izolowany Gothic II, własny slot 10, dokładna DLL x86 Release SHA-256 `B0C969C59DD0FEAE4E3748430121CF78927828B8A044E70515FA8D9EC2694BF4`, 79 komend. `player_walk_to` podał `GAME_SLOW` w 34 klatkach AI, przebył 37,781 jednostki i zakończył po 889 ms ze `reason:target_reached`, `target_reached:true`, `position_settled:true`, `settlement_ms:727` i `target_distance:4.690` przy tolerancji 25. HP pozostało 40/40, a wejście zostało zwolnione.
- Osobny `player_state` odczytany po odpowiedzi różnił się od `end_position` o 0,036 jednostki. To potwierdza stabilne zakończenie tej próby ruchu w tym punkcie; nie potwierdza przechodniości dowolnych tras ani pathfindingu.
- `w2-v15` pozostawała zamknięta (`locked:true`, state/target 0/0); ekwipunek nie zawierał `ITKE_XARDAS` ani lockpicków. Po osiągnięciu punktu podejścia `vob_interact` zwróciło `interaction_unavailable`. Nie wystąpiło zdarzenie potwierdzonej ani niepotwierdzonej interakcji, a HP pozostało 40/40. Bezpieczna ścieżka bez klucza zaliczyła test; ogólny błąd silnika nadal nie określa dokładnego powodu odmowy.
- Dla porównania, wcześniejszy przebieg bez `GAME_SLOW` na dokładnej DLL B502E63F przestrzelił ten sam punkt i zwrócił `target_overshot`, `target_distance:95.245` oraz `position_settled:true`. To odróżnia nieudaną nawigację od stabilizacji odpowiedzi.
- Harness zakończył się PASS; wszystkie istniejące save’y zachowały SHA-256, bazowa Autorun DLL/config/System DLL zostały odtworzone, kanał testowy nie miał request/lock, proces Gothica i helpery zostały zamknięte. Nie wykonano benchmarku. Kandydat lokalny; bez publikacji.

## Moduł I/G — regresja sterowania i anulowania podczas stabilizacji na dokładnej DLL 57170021 (2026-12-05)

- Izolowany Gothic II, własny slot 10, x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, 79 komend. Test `Invoke-PlayerControlTests.ps1` przeszedł: `player_move forward` przebył 251,155 jednostki przez 36 klatek AI i zakończył `duration_elapsed` z `input_released:true`; bohater miał 40/40 HP.
- `player_walk_to` na tym samym przebiegu użył `GAME_SLOW`, wykonał 8 klatek AI, przebył 38,299 jednostki, osiągnął tolerancję 45 z końcowym dystansem 15,754, zgłosił `target_reached` i `position_settled:true`; stabilizacja trwała 700 ms, a kolejny `player_state` różnił się od końca odpowiedzi o 0,011 jednostki. Nie było utraty HP ani przerwania walką.
- Własne żądanie `player_move forward` z czasem 100 ms anulowano 275 ms po publikacji. Odpowiedź miała `error_code:cancelled`, `settlement_ms:187`, `input_released:true` i zmierzony ruch 56,296 jednostki. Ponieważ anulowanie dotarło przed progiem stabilności 200 ms, potwierdza to obsługę cancel w trakcie fazy stabilizacji, a nie tylko podczas wstrzykiwania ruchu. Następny `ping` i `player_state` przeszły, gracz żył.
- Harness PASS. Slot 10 i wszystkie wcześniejsze pliki save zachowały SHA-256. Gra utworzyła kopię roboczą sześciu plików `saves/current`; po weryfikacji zgodności z własnym slotem 10 przeniesiono ją do prywatnego katalogu dowodów. Baseline Autorun DLL/config/response i System DLL odtworzono lub zweryfikowano. Gothic process ID, pełna ścieżka `[local testbed path]`; normalne zamknięcie i Alt+F4 nie zadziałały, więc po ponownym sprawdzeniu PID/ścieżki zakończono wyłącznie ten proces. Pomocnicze PID/ścieżki zapisano w `local evidence directory (excluded from package)`; po teście 0 procesów testbedu.
- Nie dodano komendy API i nie wykonano benchmarku. Wynik skrzyni bez klucza z DLL B0C969C5 pozostaje osobnym, historycznym dowodem.

## B/F — wyposażenie oraz drop/pickup na dokładnej DLL 57170021 — 2026-12-05

- Sekwencja equipment-change.pl.json przeszła 7/7 kroków w 15 371 ms. Na własnym slocie 10 jeden ITMW_1H_VLK_DAGGER (instance6760) został założony i dobyty, następnie schowany i zdjęty; odczyt silnika potwierdził brak broni w rękach i ekwipunku z jedną zachowaną sztuką. Postać była przy 40/40 HP, a końcowy ping zwrócił world_ready:true.
- Sekwencja Drop and pick up the test dagger przeszła 5/5 w 12 997 ms na tym samym SHA. item_drop zaakceptowano i odczyt ekwipunku potwierdził zmianę 1→0. vob_search znalazł rzeczywisty oCItem sztyletu w2-v2 w odległości 107,300; item_pickup wymagał obserwacji asynchronicznej, która potwierdziła powrót 0→1. Końcowy inventory zawierał jedną sztukę; broń pozostawała schowana i niezałożona; kolejny ping potwierdził kanał.
- Wyszukiwanie znalazło właściwy obiekt, lecz zgłosiło scan_time_limited:true i scan_truncated:true po 22 144 z 23 695 węzłów. Wynik potwierdza ten drop/pickup, ale nie pełny skan świata.
- Wszystkie 60 istniejących zapisów pozostało niezmienionych; kopie saves/current odpowiadające slotowi 10 zarchiwizowano lokalnie. Odtworzono/zweryfikowano baseline DLL, konfigurację, System DLL i odpowiedź; oba świeże kanały wymiany nie miały request/lock. Po testach pozostało 0 procesów testbedu.
- Obie sekwencje dotyczą dokładnie DLL 57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4. API pozostaje przy 79 komendach. Nie wykonano benchmarku ani testu instalacji paczki.

Dowody runtime i kopie kanałów wymiany są lokalne i ignorowane: equipment-sequence-57170021-slot10-run1/ oraz drop-pickup-sequence-57170021-slot10-run1/. Pozytywna interakcja z zamkniętym/kluczowanym obiektem i kompletne skanowanie świata pozostają otwarte.
