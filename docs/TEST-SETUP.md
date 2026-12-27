[🇵🇱 Polski](TEST-SETUP.md) | [🇬🇧 English](TEST-SETUP.en.md)

# Konfiguracja scenariuszy testowych

Liczba przedmiotów w `test_setup` obejmuje wszystkie egzemplarze danej instancji, także przedmioty niestakowalne. Cofanie sprawdza łączną liczbę przed usunięciem.

`spawn_npc` wymaga nazwy stałej definicji instancji NPC. Zmienna typu `C_NPC` przechowująca odwołanie nie jest definicją i zostanie odrzucona. Metadane można sprawdzić przez `daedalus_read`.

`test_setup` zmienia stan izolowanego testbedu. Domyślnie jest wyłączone. W lokalnym pliku `ZenGinDevBridge.config.json` ustaw `allow_test_setup:true` i uruchom grę ponownie. Nie włączaj tej opcji w instalacji używanej do zwykłej rozgrywki. Stan dostępności zwraca `ping` w sekcji capabilities.

Żądanie zachowuje protokół 1. Przykłady

```json
{"command":"test_setup","action":"status"}
{"command":"test_setup","action":"set_attribute","attribute":"hitpoints","value":80}
{"command":"test_setup","action":"set_talent","talent":"sneak","skill":1,"value":1}
{"command":"test_setup","action":"set_progression","level":10,"experience_points":27500,"experience_points_next_level":33000,"learn_points":10}
{"command":"test_setup","action":"give_item","instance":"ITMI_GOLD","amount":10}
{"command":"test_setup","action":"remove_item","instance":"ITMI_GOLD","amount":10}
{"command":"test_setup","action":"spawn_npc","instance":"<NPC_INSTANCE>","waypoint":"<WAYPOINT>","confirm_spawn":true}
{"command":"test_setup","action":"move_npc","vob_id":"<NPC_VOB_ID>","waypoint":"<WAYPOINT>","confirm_move":true}
{"command":"test_setup","action":"restore"}
```

`set_attribute` obsługuje hitpoints, hitpoints_max, mana, mana_max, strength i dexterity. Zmieniaj maksima przed wartościami bieżącymi. `set_talent` obsługuje one_handed, two_handed, bow, crossbow, sneak, picklock, smith, alchemy, mage, pickpocket, runes, acrobat, firemaster, regenerate i take_animal_trophy. `skill` mieści się w zakresie 0–6, a `value` 0–100. Ustawienie wartości nie odtwarza dialogu nauczyciela. `set_progression` przyjmuje pola pokazane powyżej, a pominięte zachowuje.

Dla one_handed, two_handed, bow i crossbow opcjonalne `hit_chance` (0–100) ustawia osobną wartość procentową silnika. `player_state` odczytuje ją w odpowiednim wpisie talentu. `restore` przywraca również tę wartość. Profile bojowe ustawiają ją jawnie.

Przywracanie przedmiotów sprawdza aktualną liczbę i wynik operacji. Jeśli liczba zmieniła się od zapisu wpisu, operacja jest pomijana i zgłaszana jako nieprzywrócona. Odtworzenie tworzy nowy przedmiot tego samego rodzaju.

`set_time` przyjmuje hour, minute i opcjonalnie day. `set_daedalus_int` przyjmuje symbol i value, a symbol musi należeć do lokalnej listy `test_setup_symbols` i być zmienną całkowitą bez flag const i classvar. Element tablicy wymaga jawnego element_index (0–4095, w granicach symbolu). Przywracanie cofa zmianę tego samego elementu. `spawn_npc` wymaga instancji C_NPC, istniejącego punktu WayNet i jawnego potwierdzenia. Silnik może zakolejkować pojawienie się NPC.

`move_npc` czyści kolejkę komunikatów wskazanego NPC i wysyła go do waypointu zwykłym ruchem silnika. Służy testom podążania i omijania. Odpowiedź potwierdza tylko wysłanie polecenia, dlatego przebytą drogę trzeba odczytać przez `npc_search`. NPC może przerwać marsz przez własną rutynę. Cofnięcie wymaga wczytania zapisu.

Talent kowalstwa i odblokowanie konkretnej receptury są odrębnymi stanami. W izolowanym teście kowadła po ustawieniu talentu można odczytać `PLAYER_TALENT_SMITH` i ustawić właściwy indeks, jeśli symbol został jawnie dopuszczony w lokalnej konfiguracji. Przykład dla indeksu 0 użytego w walidacji zwykłego miecza

```json
{"command":"daedalus_read","symbol":"PLAYER_TALENT_SMITH","count":13}
{"command":"test_setup","action":"set_daedalus_int","symbol":"PLAYER_TALENT_SMITH","element_index":0,"value":1}
```

Wybór receptury wymaga też odpowiednich materiałów i narzędzi. Sprawdź zmianę ekwipunku po zakończeniu dialogu. Po próbie przywróć ustawienia i wczytaj bazowy zapis, jeśli rozgrywka zmieniła przedmioty.

Odpowiedź zawiera identyfikator wpisu dziennika i odczytane wartości. `restore` cofa odwracalne wpisy od najnowszego, usuwa przywrócone wpisy z dziennika, pomija wpisy z innego świata i zgłasza wpisy nieodwracalne. Nie cofa pojawienia się NPC ani skutków dalszej rozgrywki. Po takich zmianach wczytaj bazowy zapis i uruchom ponownie grę, aby wyczyścić dziennik. Dziennik mieści 128 wpisów. Po jego zapełnieniu plugin od wersji 0.9.5 usuwa wpisy dotyczące świata, który został już wczytany ponownie, a gdy takich nie ma, odrzuca kolejne zmiany. Zmiany przedmiotów dotyczą instancji, a odtworzenie usuniętego przedmiotu tworzy nowy obiekt.

`give_item` zwraca `item_addition_unconfirmed`, gdy ponowny odczyt ekwipunku nie potwierdzi żądanej liczby. Odpowiedź zawiera `amount_before`, `amount_after` i `confirmed`. Niepotwierdzony wpis może wymagać ponownego wczytania bazowego zapisu.

Gdy silnik wykona tylko część zmiany, na przykład usunie jeden z dwóch stosów, odpowiedź ma `ok:false`, `state:"uncertain"` i `requires_baseline_restore:true`. Kolejne zmiany zwracają wtedy `setup_state_uncertain`, dopóki nie wczytasz zapisu bazowego. Akcja `status` nadal działa, a `restore` cofa tylko pozostałe, pewne wpisy.

Przy dodawaniu pojedynczego przedmiotu, którego wcześniej nie było w ekwipunku, API może ponowić wstawienie przez obiekt silnika. Pole `insertion_fallback_used` wskazuje użycie tej ścieżki.

## Inne postacie i pogoda (v1.1.0)

`set_attribute`, `set_guild`, `give_item` i `remove_item` przyjmują `vob_id` z `npc_search`. Bez niego zmieniają bohatera. `set_attitude` ustawia nastawienie postaci do bohatera, a `remove_npc` usuwa ją ze świata. Usunięcie wymaga `confirm_remove:true`, unieważnia uchwyt i nie ma cofnięcia. `restore` cofa pozostałe zmiany także u innych postaci.

`give_item` z `vob_id` skrzyni z `vob_search` przygotowuje jej zawartość. Zamek pozostaje zamknięty, a `restore` wyjmuje dodane przedmioty.

`set_weather` z wartością `rain` lub `clear` zmienia pogodę. Skutek pojawia się stopniowo i podaje go `game_state.weather`. Gdy opcja `skyEffects` w `Gothic.ini` ma wartość 0, akcja zwraca `weather_unavailable`. `set_talent` zna także `foreign_language` i `wisp_detector`.

```json
{"command":"test_setup","action":"give_item","instance":"ITMI_GOLD","amount":10,"vob_id":"<NPC_VOB_ID>"}
{"command":"test_setup","action":"set_attitude","attitude":"angry","vob_id":"<NPC_VOB_ID>"}
{"command":"test_setup","action":"remove_npc","vob_id":"<NPC_VOB_ID>","confirm_remove":true}
{"command":"test_setup","action":"set_weather","weather":"rain"}
```

## Profile

Profile beginner, intermediate, advanced, archer, mage i utility znajdują się w `tests/profiles/test-setup-profiles.json`. To wartości przykładowe do testów. Skrypt wymaga pustego dziennika i jawnego `-AllowMutations`. Po zastosowaniu odczytuje `player_state`. W przypadku błędu próbuje cofnąć wpisy. Profil nie dobiera wyposażenia ani nie uczy przez dialog.

```powershell
& .\client\powershell\Invoke-DevBridgeTestProfile.ps1 -GameRoot $gameRoot -Profile utility -AllowMutations
```

Przedmioty dodawaj przez `give_item`, a wyposażenie wybieraj przez `inventory_list` i `inventory_equip` po osobnym włączeniu `allow_world_interactions`. Potwierdź stan ponownym odczytem. Do nauki i rzemiosła w naturalnej rozgrywce potrzebne są właściwe dialogi i obiekty świata.
Usuwanie przedmiotów uwzględnia wszystkie egzemplarze danej instancji. Aktywne wyposażenie jest chronione przez silnik. Jeśli brakuje niewyposażonych egzemplarzy, operacja zwraca `item_equipped_conflict` przed zmianą ekwipunku. Zdejmij wyposażenie przed ponowieniem operacji.


Usuwanie `remove_item` obejmuje cały dostępny stos do żądanej liczby w jednej operacji silnika. Dla przedmiotów niestakowalnych nadal sprawdzana jest każda sztuka.
