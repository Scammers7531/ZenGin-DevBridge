[🇵🇱 Polski](D5-INTERACTIONS.md) | [🇬🇧 English](D5-INTERACTIONS.en.md)

# D5: Zamki, wytrychy, drabiny, pływanie, wspinaczka, drzwi, rzemiosło

Status: BADANIE. Zasada: używać mechanizmów gry (`vob_interact`, dialog, wejście), nie omijać ich bezpośrednim wywołaniem metod silnika.

| Obszar | Co jest | Czego brak | Decyzja |
| --- | --- | --- | --- |
| Zamki i wytrychy | `lock_state` (odczyt), `vob_focus` + `vob_interact` | Bezpośrednie `PickLock/Unlock` (omija mechanikę) | Nie wystawiać. Wytrych idzie przez zwykłą interakcję z obiektem; obserwacja `lock_state` przed/po. |
| Drabiny | `oCMobLadder` rozpoznawane w `scanPassages`; `body_state.name` = `climb` w `player_state` | Wspinanie kontrolowane | Nawigacja raportuje drabiny jako przejścia (Door/Ladder), nie próbuje wspinać; wspinanie przez `vob_interact`/wejście do potwierdzenia. |
| Pływanie, nurkowanie | `body_state` (`swim`, `dive`) | Sterowanie w wodzie | Tylko obserwacja; ruch przez `player_move` w wodzie do potwierdzenia (RT-V05-03). |
| Wspinaczka brzegu | `body_state` (`climb`) | Wejście inicjujące | Skok `jump_forward` jest eksperymentalny; wspinanie wynika z gry. |
| Drzwi | `oCMobDoor` w `scanPassages`, `vob_interact` | Gwarancja otwarcia | Tras przez drzwi nie zakładać jako przechodnich; `route_blocked_by_passage` + `vob_interact` + ponowny marsz (RT-C-37). |
| Rzemiosło (kowadło, alchemia) | `vob_interact` na `oCMobInter`, dialogi | Wybór receptury | Przez UI gry; asercja na zmianę ekwipunku (`inventory_list` przed/po). |

## Hipotezy (UNVERIFIED)
- Wytrych: interakcja z zamkniętą skrzynią z wytrychem w ekwipunku uruchamia minigrę klawiszami `GAME_LEFT/RIGHT`; automatyzacja wymaga zmierzenia protokołu wejścia.
- Drabina: wejście do `oCMobLadder` przez `vob_interact` przenosi bohatera do animacji wspinania.

## Eksperyment dla agenta lokalnego (RT-D5)
1. Skrzynia zamknięta: `lock_state` (zapisz), `vob_focus` + `vob_interact` bez wytrychów, potem z wytrychami; po każdym `lock_state`, `inventory_list`.
2. Drabina: `mob_inspect` na `oCMobLadder`, `player_walk_to` pod drabinę, `vob_interact`; w tle `monitor` gracza i `player_state.body_state.name`.
3. Woda: wejście do jeziora ręcznie, `player_state.body_state` (swim/dive), potem `player_move` forward w wodzie: zmiana pozycji.
4. Kowadło: `vob_interact` na kowadle, ręczne wykonanie, `inventory_list` przed/po.
Oczekiwane dane: odpowiedzi `lock_state`/`player_state` przed/w trakcie/po i czas każdej akcji. Wyniki mapują się na RT-C-13, RT-C-37, RT-V05-03.
