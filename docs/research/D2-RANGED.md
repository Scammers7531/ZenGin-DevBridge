[🇵🇱 Polski](D2-RANGED.md) | [🇬🇧 English](D2-RANGED.en.md)

# D2: Łuk i kusza (tryby, celowanie, strzał, obserwacja)

Status: BADANIE, NOT IMPLEMENTED. DevBridge tylko czyta stan (`player_state.progression.ranged`: uzbrojony dystansowo, amunicja).

## Potwierdzone w nagłówkach
- `oCNpc`: `FightAttackBow()` @0x0067F700, `EquipFarWeapon(oCItem*)` @0x0073A310, `IsMunitionAvailable(oCItem*)` @0x0073C6E0, `HasMunitionInHand(oCItem*)` @0x00744040, wirtualne `DoShootArrow(int)` @0x007446B0, `DoInsertMunition(zSTRING const&)`, `DoRemoveMunition()`, `SetWeaponMode(int)`.
- Komunikaty ataku (`oNpcMessages.h`, `oCMsgAttack`): `EV_ATTACKRUN`, `EV_AIMAT`, `EV_SHOOTAT`, `EV_ATTACKBOW`.
- Wejście: `GAME_ACTION` (strzał/atak), `GAME_WEAPON` (dobycie), `GAME_UP` i inne w `zInput_Const.h`.
- Tryby broni: stałe `WMODE_*` (dla magii i walki wręcz już używane w kontrolerze walki).

## Hipotezy (UNVERIFIED)
1. Dobycie broni dystansowej: `weapon_draw` z aktywną bronią dystansową daje `WMODE_BOW`/`WMODE_CBOW` (do potwierdzenia nazwy stałej w tej wersji).
2. Celowanie odbywa się przez `focus` wroga (`SetFocusVob`) i trzymanie `GAME_ACTION`; puszczenie oddaje strzał. Czas napinania zależy od animacji.
3. Trafienie można obserwować przez `damage_history` celu lub zdarzenia obrażeń, a użycie amunicji przez spadek `amount` w ekwipunku.

## Ryzyka
- `DoShootArrow` wywołany bezpośrednio omija animację i grę: nie używać. Preferowany jest mechanizm gry (wejście).
- Brak strzały w kołczanie: zachować się jak gra (brak strzału); wynik raportować jako `no_ammunition`.

## Proponowana implementacja
`combat_engage` z `tactics:"ranged"` (opt-in): wybór celu przez focus, `GAME_ACTION` jako puls o długości zmierzonej w eksperymencie, kończenie po `N` strzałach lub braku amunicji. Obserwacja: `ammo_before/after`, `damage_history`. Bez fabrykowania wyniku trafienia.

## Eksperyment dla agenta lokalnego (RT-D2)
Wymagania: bohater z łukiem i 20 strzałami, cel (owca) 800–1500 j. od bohatera na otwartym terenie, `allow_combat_control:true`.
1. `weapon_draw` (jeżeli komenda przyjmuje tryb), potem `player_state`: `ranged.munition_in_hand`, `weapon_mode` (zapisz liczby).
2. Ręcznie: celuj w owcę i strzel raz. W tle `events_read` i `monitor` gracza: zapisz zmianę `weapon_mode`, czas napinania, `damage_history` celu, ubytek amunicji.
3. Powtórz 3 razy, ręcznie z różnymi czasami przytrzymania. Wynik: zależność czas przytrzymania → strzał.
4. Dopiero z tymi liczbami zaprojektować puls `GAME_ACTION` i eksperymentalny kontroler (nowy build, zgoda opiekuna).
Oczekiwane dane: tabela (próba, czas przytrzymania, `weapon_mode` przed/w trakcie/po, amunicja, obrażenia).
