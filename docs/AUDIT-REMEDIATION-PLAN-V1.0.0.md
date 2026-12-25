[🇵🇱 Polski](AUDIT-REMEDIATION-PLAN-V1.0.0.md) | [🇬🇧 English](AUDIT-REMEDIATION-PLAN-V1.0.0.en.md)

# Plan napraw do v1.0.0

Punkt odniesienia `323e4777d68d2a3fb14f7d8e69a4b09b0afd20a2`. [Rejestr](AUDIT-FINDINGS-V1.0.0.md) zawiera dokładne miejsca i dowody, [testy](AUDIT-TEST-PLAN-V1.0.0.md) kryteria odbioru. Poniżej kolejność pracy dla wykonawcy. Nie wdrożono żadnej z proponowanych zmian.

## 1. Zabezpieczyć pomiar przed zmianą zachowania

- A11, A07, A08. Osobny commit testów. W Receive-Request odróżnić zajęty plik od wadliwego JSON, zachować pierwotny termin, zanotować czas i wyjątek. Wykonanie liczyć po poprawnym odbiorze. Dodać przypadek trwałej niedostępności. Żadnego automatycznego ponowienia operacji.
- Zablokować mieszanie prób w agregacji przez klucz DLL, macierz, scenariusz, sesja, numer podejścia. Zachować pierwszą próbę, wynik powtórki i powód powtórzenia. Dla anulowania rozdzielić żądanie, rozpoznaną przyczynę i pomiar wejścia. Odtworzyć T07/T08 na istniejących danych przed użyciem nowych wyników. Nie edytować archiwalnych plików.

## 2. Zamknąć dwa P1

1. A01 z A15. Najpierw test maszyny stanów publikacji T01 bez silnika. W Plugin.ipp zachować wyłącznego właściciela wyniku aż do potwierdzonego rozstrzygnięcia stanu pliku. Zastąpić niejednoznaczną odpowiedź logiczną rozróżnieniem zgodności, braku, innego właściciela i błędu przejściowego. Dla błędu po skutku wolno ponawiać tylko pracę nad wynikiem i sprzątanie. Nie usuwać obcego żądania. Ograniczyć częstotliwość ponowień, nie czekać na dysk w hooku. Dla sygnału gotowości oddzielnie zwrócić zakończenie pracy. Żadnych wskaźników gry w pracowniku.
2. A02 z A12. T02 powinien najpierw ujawnić różnicę między zatrzymaniem bieżącego zestawu a blokadą nowego procesu. W Query centralnie sprawdzać tożsamość i minimalną kopertę odpowiedzi zwykłych i późnych. W TestSuite odczyt stanu nie potwierdza mutacji. Utrzymać stan odzyskiwania przypisany do ID i właściciela przez wszystkie kroki do weryfikacji generacji, operacji, slotu i odcisku. Nie rozliczać znacznika utworzonego później. Zachować jawną decyzję operatora jako oddzielną ścieżkę.
3. Duże ryzyko regresji obu prac. Osobne commity natywne i klienckie, kontrola stary klient z nową DLL oraz nowy klient z bazą. Nie gwarantować wykonania dokładnie raz po utracie procesu gry. Przy nierozstrzygniętym wyniku blokować mutacje. Każde niepowodzenie T01 lub T02 zatrzymuje przejście do wydania.

## 3. Zabezpieczyć stan i kontrakt

- A03, A13, A21 po etapie 2. T03 i T06. W Lifecycle.ipp zachować idempotencję identycznej operacji, rozliczać rzeczywisty typ i slot, oddzielić zamiar od zmiany metadanych. Dla częściowego usunięcia zachować ilości sprzed operacji i potwierdzony stan końcowy. Niejednoznaczność wymaga odtworzenia bazy. Nie odtwarzać w ciemno przedmiotów. Wysokie ryzyko niespójnego stanu, tylko zapisy jednorazowe.
- A04, A05, A19 równolegle po etapie 1. Najpierw kontrprzykłady T04. Uzupełnić katalog i generator, porównać obie wersje API, przykłady i rzeczywiste odmowy. Nie zaostrzać globalnie dodatkowych pól. Uzgodnić minimalny wariant błędu z A12. Średnie ryzyko niezgodności klientów.
- A06, A20, A23 po etapie 2. T05 potwierdza lub obala hipotezy. Tylko przy potwierdzeniu skorygować ważność stanu oczekującego. Nie zastępować sprawdzenia tożsamości dereferencją starego adresu. Wysokie ryzyko zmiany cyklu życia.

## 4. Domknąć dowody i dystrybucję

- A09, A10 po przygotowaniu T06. Gdy naturalna akcja również się nie udaje, poprawić warunki i pozostawić NOT RUN do uzyskania kontroli dodatniej. Jeśli zawodzi tylko API w dwóch niezależnych odtworzeniach, diagnozować dokładnie ten handler i powtórzyć test. Ryzyko zmiany ekwipunku, wymagany bilans.
- A14, A24. T07 i T08. Najpierw skorygować interpretację, potem tylko potwierdzoną niezgodność licznika. Nie zmieniać polityki wyboru celu, klawiszy, limitów ani planowania drogi. Porównać ten sam zapis i ten sam wariant.
- A16, A22. T09 po zamrożeniu zmian natywnych. Bez atrybucji nie optymalizować. A17, A18 i T10 na końcu. Zapisać wersje i sumy, sprawdzić spójność wszystkich bieżących odnośników PL/EN, pozostawić historyczne tagi i pakiety.

Każdy pakiet zmian powinien wskazywać ID, bazę, reprodukcję, oczekiwany wynik, test przed i po, zakres regresji, hash DLL lub klienta i decyzję. Odrzucić zmianę pogarszającą bezpieczeństwo, odtworzyć ostatni sprawdzony wariant na gałęzi roboczej. Wysoki koszt przebudowy ani estetyka plików nie uzasadniają łączenia napraw z refaktoryzacją.
