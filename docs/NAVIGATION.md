[🇵🇱 Polski](NAVIGATION.md) | [🇬🇧 English](NAVIGATION.en.md)

# Nawigacja autonomiczna

## Wersja v0.9.0

Cel waypoint jest porównywany z pozycją modelu postaci po uwzględnieniu
zmierzonej wysokości jego początku nad podłożem. Projekcja wymaga poprawnych
trafień podłoża w pobliżu waypointu i przy bohaterze.

Klient wysyła żądanie anulowania także po odczytaniu pliku żądania przez
plugin. Brak odpowiedzi pozostawia wynik niepotwierdzony.

Projekt hybrydowy i ograniczenia opisuje [raport badań](archive/v0.9.0/V0.9.0-NAVIGATION-RESEARCH.md).
Kontroler przewiduje krótki ruch aktywnych NPC. Pola `navigation.obstacle_samples`
i `navigation.avoidance_steps` liczą próbki i aktualizacje obejścia.
`navigation.observed_traversal_states` zawiera próbkowane stany skoku,
wspinania, pływania i nurkowania. Obecność stanu nie potwierdza przejścia.
Po zatrzymaniu z powodu ruchomej przeszkody możliwy jest wynik `dynamic_obstacle`.
Kontroler nie uruchamia drabin.

Zamknięte drzwi na trasie są przejściem, a nie ścianą. Gdy
`allow_world_interactions` jest włączone, kontroler otwiera je tą samą natywną
interakcją co `vob_interact`. Faza ma wtedy nazwę `opening_door`. Drzwi zamknięte na klucz wymagają
posiadania klucza. Bez niego kontroler szuka innej drogi, a gdy jej nie ma,
kończy z wynikiem `door_locked`. Nie używa wytrychów i nie omija blokad
fabularnych. Pole `navigation.passage` opisuje ostatnie drzwi, w tym
`required_key_instance`, a `navigation.doors_opened` podaje liczbę otwartych.
W grze potwierdzono otwarcie i przejście dwojga drzwi otwieranych kluczem oraz
wynik `door_locked` bez klucza. Pole `passage.locked` podaje stan z chwili
wykrycia drzwi.

Gdy zwykła droga zawiedzie, a cel leży wyżej, kontroler szuka krawędzi podłogi
celu. Obsługuje różnicę poziomów od 50 do 320 jednostek i odległość celu do 700.
Podchodzi do stopy ściany i wspina się tylko wtedy, gdy silnik potwierdzi, że
krawędź jest osiągalna. Używa tego samego skoku co `player_move` z
`native_jump:"standing"`. Fazy to `finding_ledge`, `approaching_ledge`
i `climbing_ledge`. `navigation.ledges_climbed` liczy pokonane krawędzie, a
`navigation.rejected_ledges` podaje odrzucone miejsca z polem `state`:
`not_reached`, `not_offered` albo `not_climbed`. Kontroler nie zeskakuje z
krawędzi i nie przeskakuje przepaści. Wspinanie nie dotyczy podążania ani celów
podanych przez `vob_id`. Jest funkcją eksperymentalną: w części miejsc kończy się
wynikiem `navigation_blocked`.

Jeżeli stojący NPC blokuje drogę dłużej niż 1,5 sekundy, lokalny planer wyznacza
obejście. `navigation.obstacle_detours` liczy takie próby, najwyżej trzy.
`navigation.goal_occupied` oznacza, że punkt celu leży wewnątrz obiektu, na
przykład pnia. Kontroler staje wtedy obok niego w granicach `tolerance`. Zbyt
mała tolerancja kończy się wynikiem `navigation_blocked`. Leżące ciała nie są
przeszkodami.

Po zwolnieniu wejścia postać może się jeszcze przesunąć i opuścić granice
`tolerance`. Kontroler wraca wtedy do celu, najwyżej dwa razy, co liczy pole
`navigation.arrival_corrections`. Końcową pozycję ocenia z tą samą tolerancją.
Jeżeli próby nie wystarczą, wynikiem jest `target_overshot`. Korekta nie dotyczy
podążania ani celów interaktywnych.

Obejście początkowego nakładania się brył wymaga rzeczywistego nakładania.
Dla pozostałych przeszkód każdy rozważany kierunek musi zachować odstęp
w przewidywanej trajektorii.

Wyniki wersji v0.9.0 i ograniczenia opisuje [raport walidacji](archive/v0.9.0/V0.9.0-NAVIGATION-VALIDATION.md).

Komenda `player_navigate` wykonuje ruch za pomocą zwykłego wejścia bohatera. Wymaga
`allow_player_control:true` w lokalnej konfiguracji. Protokół pozostaje w wersji 1.
Dotychczasowe komendy zachowują swoje kontrakty.

## Przykłady

```json
{"command":"player_navigate","target":[1200,900,4500],"mode":"auto","duration_ms":90000}
```

```json
{"command":"player_navigate","waypoint":"NW_CITYHALL_UPSTAIRS_01","mode":"waynet"}
```

```json
{"command":"player_navigate","vob_id":"w2-v1","follow":true,"tolerance":250,"follow_start_distance":450,"duration_ms":30000}
```

Podaj dokładnie jedno z pól `target`, `waypoint`, `vob_id`. Identyfikator VOb
pochodzi z bieżącego świata. `follow` wymaga NPC i identyfikatora. `mode` przyjmuje
`auto`, `direct` lub `waynet`. W trybie automatycznym dłuższe podróże próbują
WayNetu, a krótkie odcinki są realizowane lokalnie. Cel interaktywny korzysta
z wolnej pozycji interakcji, jeśli silnik ją udostępnia. W przeciwnym razie
kontroler sprawdza ograniczony zestaw pozycji wokół obiektu, uwzględniając jego
orientację, podłoże i przechodniość. Może ponowić podejście z innej strony.
`interaction_ready` jako powód zakończenia oznacza, że silnik potwierdził
gotowość po zatrzymaniu. `target_reached` i `target_distance` nadal opisują
osiągnięcie tolerancji pozycji. Dojście nie uruchamia interakcji ani dialogu.
Gotowość należy sprawdzić przez odpowiednią komendę przed interakcją.

`duration_ms` wynosi 1000–175000 ms, a czas żądania ogranicza również termin
IPC. `tolerance` wynosi 30–600 jednostek. Podążanie zatrzymuje ruch wewnątrz
tolerancji i wznawia po przekroczeniu `follow_start_distance`. Anulowanie
korzysta ze znacznika anulowania żądania. Odpowiedź zawiera pozycje, powód,
`input_released` oraz obiekt `navigation` z fazą, liczbą przeplanowań,
objazdów i pomiarów geometrii.

`follow_completed` mówi tylko, że minął czas podążania. O skuteczności świadczą
pola obiektu `navigation`: `follow_in_band_ms` podaje czas, w którym odległość nie
przekraczała `follow_start_distance`, `follow_target_present_at_end` obecność celu
na końcu, a `follow_distance_at_end` ostatnią odległość albo `null`.

## Algorytm i ograniczenia

Graf WayNet jest budowany porcjami w kolejnych aktualizacjach. Planer Dijkstry rozważa kilka możliwych
wejść i wyjść z grafu. Krawędzie WayNetu wyznaczył autor świata, dlatego blokadę
stwierdza na nich dopiero brak ruchu. Poza grafem kontroler sprawdza promienie na
wysokości ciała, liczone od stóp z natywną wysokością kroku, oraz próbki podłoża. Po wykryciu przeszkody kontroler uruchamia lokalne
wyszukiwanie A* na ograniczonej siatce. Sprawdza przejścia promieniami
w kolejnych aktualizacjach. Monitor postępu wykrywa utrzymujące się zejście
z trasy. Uwzględnia skróty, w których kontroler pomija punkt pośredni, bo następny
jest już bezpośrednio dostępny. Po niepowodzeniu kontroler może wykluczyć krawędź i przeplanować
trasę. Nie ma globalnej siatki przechodniości. Promienie nie symulują pełnej
kolizji postaci ani animacji. Wąskie przejścia, ruchome przeszkody, drzwi,
drabiny, strome zbocza i różne piętra mogą wymagać osobnej interakcji lub
zakończyć się bez znalezienia drogi. Poza drzwiami kontroler nie uruchamia obiektów.

Walka, obrażenia, dialog, utrata celu i zmiana świata przerywają ruch.
Po przerwaniu klient może wysłać nowe żądanie. Nie ma automatycznego
wznowienia po walce lub dialogu. Liczniki `navigation_tick` i
`navigation_geometry` są dostępne w danych wydajności `combat_status`.
Pole `local_expanded` podaje liczbę rozwiniętych komórek lokalnych wyszukiwań.
Pole `position_samples` zawiera do 100 próbek pozycji, pobieranych co około
2 sekundy, wraz z czasem od rozpoczęcia żądania. Pola `steering`, `heading`,
`phase` i `movement_requested` opisują punkt sterowania, orientację postaci,
fazę i żądanie ruchu w chwili próbki. Pierwsza próbka może zawierać zerowy
punkt sterowania przed rozpoczęciem ruchu.
Wyczerpanie lokalnego budżetu oznacza `navigation_blocked`, bez rozstrzygania
osiągalności celu w całym świecie. Wyniki runtime i znane ograniczenia będą
zapisane w raporcie wersji.

Jeżeli po rozpoczęciu sterowania bohater nie przemieści się poziomo o co najmniej
30 jednostek w ciągu 8 sekund, kontroler próbuje innego wejścia WayNet, jeśli
ma dostępny limit przeplanowań. W przeciwnym razie kończy żądanie z `navigation_blocked`.
Zmiana punktu obejścia nie zeruje tego pomiaru. Pole `navigation.stall_detected`
wskazuje wykryty postój, także gdy kontroler spróbuje innej trasy WayNet.
Oczekiwanie podczas podążania zeruje pomiar.

Pozycja interakcji jest pobierana z silnika w odległości do 300 jednostek od
obiektu. Wybrany objazd pozostaje aktywny do osiągnięcia punktu lub wykrycia
braku postępu. Gotowość do interakcji należy sprawdzić osobno.

Jeżeli silnik nie poda wolnej pozycji, kontroler wyznacza kandydatów na
podstawie podłoża i wysokości bohatera nad podłożem. Wyszukiwanie jest
rozłożone na kolejne aktualizacje i ograniczone liczbą prób.
Nie potwierdza to gotowości do interakcji. Powtarzane objazdy bez poprawy
odległości mogą uruchomić przeplanowanie. `navigation.detour_loop_detected`
sygnalizuje wykrycie takiej pętli. Nie wszystkie przejścia między piętrami
ani zamknięte przestrzenie dają się pokonać.

Po niestabilnym zatrzymaniu podejście do obiektu może wybrać inną pozycję
i wznowić ruch w granicach limitu prób. Pola `settlement_max_horizontal_step`
i `settlement_max_vertical_step` podają największe przesunięcia między
próbkami ostatniej fazy zatrzymywania, w jednostkach świata. Gotowość silnika
nie gwarantuje wykonania interakcji. Sprawdź jej wynik osobnym poleceniem.

## Pomiar aktualizacji

`combat_status` udostępnia rozłączne przedziały `navigation_update.histogram_us`.
Różnice liczników przed i po trasie pozwalają wyznaczyć górne ograniczenie p95
czasu aktualizacji w mikrosekundach. Wartość `gt_1000us` nie daje dokładnego p95.

## Sprawdzanie połączeń z WayNetem

Kontroler rzutuje punkty pośrednie WayNet na wysokość początku
modelu bohatera. Sprawdzanie połączeń z grafem odbywa się w ograniczonych
porcjach na wątku gry. Gdy najbliższe punkty nie mają bezpośredniego
połączenia, kontroler sprawdza szerszy, nadal ograniczony zbiór kandydatów.
Raycasty są przybliżeniem korytarza i nie dowodzą przechodniości całej trasy.

W wyniku nawigacji opcjonalne `last_geometry_failure` zawiera `reason`,
`from` i `to` ostatniego zapisanego odrzuconego odcinka. Brak pola oznacza
brak zapisanego odrzucenia. Wyniki i ograniczenia podaje
[raport walidacji](archive/v0.9.0/V0.9.0-NAVIGATION-VALIDATION.md).