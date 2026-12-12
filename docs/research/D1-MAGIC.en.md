[🇵🇱 Polski](D1-MAGIC.md) | [🇬🇧 English](D1-MAGIC.en.md)

# D1: Magic (ReadySpell, spell book, casting)

Status: RESEARCH, NOT IMPLEMENTED. No DevBridge command casts spells. This document separates header facts from hypotheses and gives the local agent an exact experiment.

## Sources
- Headers in `third_party/gothic-api/ZenGin/Gothic_II_Addon/API`: `oNpc.h`, `oMagic.h`, `oNpcMessages.h`, `zInput_Const.h` (pinned gothic-api commit).
- Public Daedalus documentation (external script function names): `AI_ReadySpell`, `AI_UnreadySpell`. No code was copied.

## Confirmed in the headers (G2A signatures and addresses)
- `int oCNpc::ReadySpell(int, int)` @0x006802E0, `int oCNpc::UnreadySpell()` @0x00680480.
- `oCMag_Book`: `Register(oCSpell*|oCItem*|int, int)`, `DeRegister`, `Open(int)` @0x00476F60, `Close(int)`, `Spell_Setup(...)`, `Spell_Invest()`, `Spell_Cast()`, `Spell_Open(int)`, `StopSelectedSpell()`, `GetSelectedSpell()`, `GetSelectedSpellNr()`, `SetFrontSpell(int)`, `DoOpen`, `DoClose`.
- Magic messages in `oNpcMessages.h` (`oCMsgMagic`): among them `EV_OPEN`, `EV_CLOSE`, `EV_READY`, `EV_UNREADY`, `EV_CASTSPELL`.
- Input constants: there is no "spell slot" key; there are `GAME_ACTION`, `GAME_WEAPON` and others. Slot 1..10 selection has no constant in `zInput_Const.h` (UNVERIFIED, may go through `keyNo`).
- `player_state.progression.magic` (v0.5.0) already reads mana, active spell, category and `book_active`. These are field reads, not proof that casting works.

## Hypotheses (UNVERIFIED, not facts)
1. The second `ReadySpell` argument is the invested mana and the first is a slot number or spell ID. Reason: the argument order of `AI_ReadySpell(npc, spellID, investMana)`. The binding between the script external and the C++ method is not confirmed in this repository.
2. Casting needs the `WMODE_MAGIC` state and an active book (`Open`), then `GAME_ACTION` held through `Spell_Invest` and released for `Spell_Cast`.
3. Cancelling may go through `StopSelectedSpell()` or `UnreadySpell()`.

## Risks
- Calling `ReadySpell` with a wrong argument may leave the character in an intermediate state (book open, input pressed). That is why no command was added.
- Compatibility with other ZenGin versions is not assumed (addresses are G2A NotR only).

## Proposed implementation (after confirmation)
A `combat_cast` command (opt-in, `allow_combat_control`, experimental): inputs `slot`, `invest_mana`, `target_vob_id`; a multi-frame controller like `combat_engage` with a hard deadline, cancellation and always `UnreadySpell` at the end. The result comes from observation only (mana before/after, `Spell_InCast`, damage event), with no assumption of effectiveness.

## Experiment for the local agent (RT-D1)
Needs: a character with a rune in a slot (for example fireball), `allow_test_setup:true` (to add mana), a target (sheep) in range.
1. `player_state`: record `progression.magic` (mana, `active_spell_nr`, `book_active`).
2. Manually in game: select the spell by key and cast; meanwhile run `monitor` `target_type:"player"` for 10 s and `events_start`/`events_read` (damage). Record the order of `book_active`, `active_spell_nr`, mana change.
3. `script_trace` `start` with `tracepoints:["AI_READYSPELL"]` (if it exists as a script function; externals may not be traceable). Record whether the game calls it during a manual cast.
4. Only then (a new build with a diagnostic command that needs the maintainer's approval) call `ReadySpell(slot, 0)` on a dummy/sheep and observe: does it open the book, change `active_spell_nr`, can it be cancelled by `UnreadySpell`.
Expected data: a table (action, `book_active`, `active_spell_nr`, mana, `weapon_mode`, time). PASS only after 3 repetitions and clean input release.
