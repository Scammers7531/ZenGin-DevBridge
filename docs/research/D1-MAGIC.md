[🇵🇱 Polski](D1-MAGIC.md) | [🇬🇧 English](D1-MAGIC.en.md)

# D1: Magia (ReadySpell, księga zaklęć, rzucanie)

Status: BADANIE, NOT IMPLEMENTED. Żadna komenda DevBridge nie rzuca zaklęć. Dokument rozdziela fakty z nagłówków od hipotez i podaje dokładny eksperyment dla lokalnego agenta.

## Źródła
- Nagłówki `third_party/gothic-api/ZenGin/Gothic_II_Addon/API`: `oNpc.h`, `oMagic.h`, `oNpcMessages.h`, `zInput_Const.h` (przypięty commit gothic-api).
- Dokumentacja Daedalus (publiczna, nazwy zewnętrznych funkcji skryptowych): `AI_ReadySpell`, `AI_UnreadySpell`. Nie kopiowano żadnego kodu.

## Potwierdzone w nagłówkach (sygnatury i adresy G2A)
- `int oCNpc::ReadySpell(int, int)` @0x006802E0, `int oCNpc::UnreadySpell()` @0x00680480.
- `oCMag_Book`: `Register(oCSpell*|oCItem*|int, int)`, `DeRegister`, `Open(int)` @0x00476F60, `Close(int)`, `Spell_Setup(...)`, `Spell_Invest()`, `Spell_Cast()`, `Spell_Open(int)`, `StopSelectedSpell()`, `GetSelectedSpell()`, `GetSelectedSpellNr()`, `SetFrontSpell(int)`, `DoOpen`, `DoClose`.
- Komunikaty magii w `oNpcMessages.h` (`oCMsgMagic`): m.in. `EV_OPEN`, `EV_CLOSE`, `EV_READY`, `EV_UNREADY`, `EV_CASTSPELL`.
- Stałe wejścia: brak klawisza „slot zaklęcia"; są `GAME_ACTION`, `GAME_WEAPON` i inne. Wybór slotu 1..10 nie ma stałej w `zInput_Const.h` (UNVERIFIED, może iść przez `keyNo`).
- `player_state.progression.magic` (v0.5.0) już czyta: mana, aktywne zaklęcie, kategorię, `book_active`. To są odczyty pól, nie dowód, że rzucenie działa.

## Hipotezy (UNVERIFIED, nie traktować jako fakt)
1. Drugi argument `ReadySpell` to ilość inwestowanej many, a pierwszy to numer slotu lub ID zaklęcia. Przesłanka: kolejność argumentów `AI_ReadySpell(npc, spellID, investMana)`. Wiązanie między zewnętrzną funkcją skryptu a metodą C++ nie jest potwierdzone w tym repozytorium.
2. Rzucenie wymaga stanu `WMODE_MAGIC` i aktywnej księgi (`Open`), potem `GAME_ACTION` trzymany do `Spell_Invest`, zwolniony do `Spell_Cast`.
3. Anulowanie może iść przez `StopSelectedSpell()` lub `UnreadySpell()`.

## Ryzyka
- Wywołanie `ReadySpell` z błędnym argumentem może zostawić postać w stanie pośrednim (księga otwarta, wejście wciśnięte). Dlatego nie dodano komendy.
- Zgodność z innymi wersjami ZenGin nie jest zakładana (adresy dotyczą wyłącznie G2A NotR).

## Proponowana implementacja (po potwierdzeniu)
Komenda `combat_cast` (opt-in, `allow_combat_control`, eksperymentalna): wejście `slot`, `invest_mana`, `target_vob_id`; kontroler wieloramkowy jak `combat_engage` z twardym czasem, anulowaniem i zawsze `UnreadySpell` przy końcu. Wynik tylko z obserwacji (mana przed/po, `Spell_InCast`, zdarzenie obrażeń), bez założeń o skuteczności.

## Eksperyment dla agenta lokalnego (RT-D1)
Wymagania: postać z runą w slocie (np. kula ognia), `allow_test_setup:true` (do dodania many), cel (owca) w zasięgu.
1. `player_state`: zapisz `progression.magic` (mana, `active_spell_nr`, `book_active`).
2. Ręcznie w grze: dobierz zaklęcie klawiszem, rzuć; w tle `monitor` `target_type:"player"` 10 s i `events_start`/`events_read` (obrażenia). Zapisz kolejność: `book_active`, `active_spell_nr`, zmiana many.
3. `script_trace` `start` z `tracepoints:["AI_READYSPELL"]` (jeżeli istnieje jako funkcja skryptowa; zewnętrzne funkcje mogą nie być śledzone). Zapisz, czy gra woła funkcję przy ręcznym rzucie.
4. Dopiero potem (nowy build z diagnostyczną komendą wymagającą zgody opiekuna projektu) wywołanie `ReadySpell(slot, 0)` na kukle/owcy i obserwacja: czy otwiera księgę, czy zmienia `active_spell_nr`, czy można anulować `UnreadySpell`.
Oczekiwane dane: tabela (akcja, `book_active`, `active_spell_nr`, mana, `weapon_mode`, czas). Wynik PASS dopiero po powtórzeniu 3 razy i czystym uwolnieniu wejścia.
