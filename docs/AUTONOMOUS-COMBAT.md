# Autonomiczna walka (v0.9.5)

[🇵🇱 Polski](AUTONOMOUS-COMBAT.md) | [🇬🇧 English](AUTONOMOUS-COMBAT.en.md)

Komenda `combat_engage` ma od wersji 0.9.5 trzeci tryb: `"tactics":"autonomous"`. Bohater sam podchodzi do przeciwnika, atakuje, paruje, odskakuje i kontratakuje. Kontroler podaje silnikowi te same klawisze, których użyłby gracz. Trafienia, parowania i obrażenia rozlicza wyłącznie Gothic II. Kontroler działa lokalnie w pluginie, bez modelu językowego, usług zewnętrznych i GPU.

Tryby `legacy` (domyślny) i `adaptive` pozostały bez zmian.

## Użycie

Wymagane jest uprawnienie `allow_combat_control` w lokalnej konfiguracji. Okno gry musi być na pierwszym planie, bo silnik przyjmuje klawisze tylko wtedy.

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","tactics":"autonomous","weapon":"melee","max_duration_seconds":90,"max_attack_attempts":100}
```

| Pole | Znaczenie w trybie `autonomous` |
| --- | --- |
| `weapon` | `melee` (domyślnie: założona broń biała, a bez niej pięści), `ranged` (założony łuk lub kusza z amunicją) albo `magic` (wybrany czar z księgi). |
| `target_vob_ids` | Do 8 dalszych przeciwników. Walka kończy się po pokonaniu wszystkich wskazanych. |
| `attack_style` | `alternate` (domyślnie: ciosy boczne na zmianę), `left`, `right` albo `forward`. |
| `combo_max_steps` | Najdłuższa seria ciosów, 1–4 (domyślnie 4). Umiejętność bohatera może ją skrócić. |
| `allow_block`, `allow_dodge`, `allow_strafe`, `allow_retreat`, `allow_combo`, `allow_counterattack` | Wyłączają pojedyncze zachowania. Domyślnie wszystkie są włączone. |

Limity czasu, prób i braku postępu, warunki zakończenia oraz komendy `combat_status` i `combat_cancel` działają tak jak w pozostałych trybach. Wróg, który zaatakuje bohatera podczas walki, jest uwzględniany w obronie, ale nie wydłuża jej celu.

Gdy skończy się amunicja albo mana, bohater przechodzi na broń białą lub pięści. Jeśli okno gry jest nieaktywne dłużej niż 5 s, walka kończy się wynikiem `input_unavailable`.

## Co jest potwierdzane

Wysłany klawisz ani animacja obrony nie są dowodem skutecznej obrony. Kontroler śledzi każdy cios od pierwszej klatki do rozliczenia przez silnik i zapisuje jeden wynik:

| Wynik | Dowód |
| --- | --- |
| `hit` | Silnik wywołał `oCNpc::OnDamage` dla tego ciosu. |
| `parried` | Silnik sam uznał parowanie i wywołał `StartParadeEffects`. |
| `evaded` | W chwili rozpoczęcia ciosu bohater był w zasięgu przeciwnika powiększonym o 90 jednostek na jego krok w przód, w klatce trafienia trwał odskok lub krok w bok, a silnik nie zgłosił obrażeń ani parowania. Pola `gap_at_start` i `foe_range` pozwalają osobno wybrać ciosy, które sięgały bohatera od początku. |
| `out_of_reach` | Cios nie sięgał bohatera albo ominął go bez manewru obronnego. Nie liczy się jako obrona. |
| `interrupted` | Trafienie bohatera przerwało cios przeciwnika przed klatką trafienia. |
| `unresolved` | Zamach skończył się przed klatką trafienia, a bohater go nie przerwał. Najczęściej przeciwnik sam zrezygnował z ciosu, na przykład żeby sparować. Nie liczy się jako obrona. |

Własne ciosy bohatera mają wyniki `hit`, `parried` (sparował przeciwnik), `missed` i `aborted`. Kontratak jest liczony tylko wtedy, gdy trafił i odebrał zdrowie w ciągu 1,5 s po sparowanym lub ominiętym ciosie tego samego przeciwnika.

Zdarzenia: `combat.autonomous_maneuver` (rozpoczęty manewr wraz z powodem), `combat.blow_resolved` (wynik ciosu) i `combat.player_parry_confirmed` (bohater sparował; działa w każdym trybie i poza kontrolerem). Pełny bufor zdarzeń usuwa najpierw wpisy informacyjne, takie jak `combat.autonomous_maneuver`; rozstrzygnięcia ciosów (`combat.blow_resolved`) i potwierdzone parowania należą do wpisów ważnych i pozostają dłużej. Liczniki zawiera obiekt `tactics` w `combat_status` i w wyniku końcowym.

## Dlaczego wcześniejsze tryby słabo się broniły

Audyt kodu i analiza działania silnika wskazały konkretne przyczyny:

1. **Klawisz parowania nie działa.** Przy sterowaniu z pierwszego Gothica (`useGothic1Controls=1`) silnik w ogóle nie czyta `GAME_PARADE`. Parowanie to akcja razem z klawiszem „w tył”, a sam klawisz „w tył” daje odskok.
2. **Zwykła zasłona nie zatrzymuje zwierząt.** Silnik uznaje przeciw nim tylko odskok, i to we właściwej klatce.
3. **Ciosy boczne nie trafiały.** Silnik najpierw wykonuje AI wszystkich postaci, a dopiero potem wiadomości ataku z tej samej klatki. Cios boczny jest rozliczany tylko wtedy, gdy akcja jest wtedy nadal wciśnięta, a poprzednie tryby zwalniały ją wcześniej.
4. **Licznik parowań mierzył drugą stronę.** Silnik wywołuje `StartParadeEffects` na kontrolerze atakującego. Pole `parry_effects` i zdarzenie `combat.parry_effect` w trybach `legacy` i `adaptive` opisywały więc parowania przeciwnika. Ich działanie pozostawiono dla zgodności, a potwierdzone parowania bohatera opisuje `combat.player_parry_confirmed`.
5. **Tempo i zasięg były stałe.** Odległość liczono między środkami postaci, a ciosy wysyłano w stałych odstępach. Teraz decyduje własny test zasięgu silnika (`IsInFightRange`) i bieżąca klatka animacji.

## Wyniki

W zamrożonej macierzy bohater wygrał 100 ze 100 walk podstawowych, a tryb `adaptive` z v0.9.0 67. Otrzymywał przy tym o 85% mniej obrażeń. Z 20 walk celowo nierównych wygrał 18. Kontroler zajmuje średnio około 0,05 ms na klatkę na procesorze i5-6300U. [Walidacja](archive/v0.9.5/V0.9.5-COMBAT-VALIDATION.md) opisuje metodę, wyniki poszczególnych scenariuszy i ograniczenia.

Tryb nie gwarantuje wygranej. Najsłabiej wypada walka z trzema zębaczami naraz (3 z 5), a mag bywa raniony, gdy przeciwnik podejdzie blisko.

## Architektura

| Rozwiązanie | Zalety | Dlaczego nie samodzielnie |
| --- | --- | --- |
| Automat stanów (FSM) | Tani, przewidywalny, łatwo go związać z fazą animacji. | Przy kilku wrogach i broniach liczba przejść szybko rośnie. |
| Drzewo zachowań | Czytelny podział na zachowania. | Nie zna faz ciosu; okna trwające kilka klatek trzeba i tak obsłużyć osobno. |
| Utility AI | Dobrze porównuje cele i pozycje. | Ocena w każdej klatce łatwo przerywa rozpoczęty cios. |
| **Hybryda (wybrana)** | Automat śledzi fazy silnika, ocena punktowa wybiera cel tylko wtedy, gdy bohater jest wolny, a obrona ma pierwszeństwo. | — |

Rdzeń (`src/combat/AutonomousCombat.*`) nie zna typów silnika: dostaje opis sytuacji i zwraca klawisze na jedną klatkę, dzięki czemu testuje się go bez gry. Adapter (`src/AutonomousCombatRuntime.ipp`) odczytuje fakty z silnika, podaje klawisze i rozlicza ciosy.

Podejście korzysta z tych samych sprawdzeń terenu co nawigacja: prosta droga, potem lokalne obejście, a na końcu sieć punktów drogi. Osobny kontroler nawigacji nie jest uruchamiany, więc oba kontrolery nigdy nie sterują bohaterem jednocześnie. Bohater obraca się z ograniczoną prędkością.
