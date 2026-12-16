// ZenGin DevBridge — przenośna logika kontrolera walki (v0.4.5, etap chmurowy).
//
// Plik nie zawiera żadnych nagłówków silnika ani Union/Gothic API. Zawiera wyłącznie
// reguły decyzyjne: kolejność warunków zakończenia, wykrywanie postępu, zliczanie
// trafień z rejestru obrażeń i ocenę limitu braku postępów. Adaptery odczytujące
// obiekty gry (oCNpc, zCVob, zEventManager) pozostają w Lifecycle.ipp i przekazują
// tutaj już odczytane wartości.
//
// Status: napisany + skompilowany + zweryfikowany testami jednostkowymi (g++/clang).
// Nie jest jeszcze podłączony do src/Lifecycle.ipp; integracja wymaga kompilacji
// MSVC x86 i testów runtime w Gothic II.

#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace devbridge::combat {

// Powody zakończenia kontrolera w kolejności sprawdzania zgodnej z processPendingCombatController().
// Warunki stanu gry (świat, gracz, pauza, menu) są sprawdzane przed tą logiką przez adapter.
enum class TerminalReason {
    None,
    TargetDead,
    TargetUnconscious,
    FirstHit,
    HitCountReached,
    MinimumPlayerHealthReached,
    TimedOut,
    NoProgress,
};

// Stan kontrolera potrzebny do decyzji o zakończeniu. Wartości odczytuje adapter.
struct TerminalInputs {
    bool targetDead = false;
    bool targetUnconscious = false;
    // Wartość stopCondition z żądania: "target_neutralized", "first_hit", "hit_count" lub inna.
    std::string_view stopCondition;
    int targetHits = 0;
    int requiredHits = 0;
    int playerHealth = 0;
    int minimumPlayerHealth = 0;
    std::uint64_t nowMs = 0;
    std::uint64_t deadlineMs = 0;
    std::uint64_t lastProgressAtMs = 0;
    std::int64_t noProgressLimitMs = 0;
};

// Zwraca powód zakończenia albo None, gdy kontroler może działać dalej.
// Kolejność: cel martwy, cel nieprzytomny (tylko target_neutralized), warunek trafień,
// minimalne HP gracza, przekroczony deadline, brak postępu.
TerminalReason evaluateTerminal(const TerminalInputs& in);

// Nazwa powodu w formacie zgodnym z polem "reason" w odpowiedziach API.
std::string_view toReasonString(TerminalReason reason);

// Czy zakończenie oznacza sukces (finishCombatController(true, ...)).
bool isSuccessfulTerminal(TerminalReason reason);

// Sprawdzenie, czy od ostatniego postępu minął limit. Zegar cofnięty (now < last) nie jest stall.
bool isNoProgress(std::uint64_t nowMs, std::uint64_t lastProgressAtMs, std::int64_t limitMs);

// Postęp dystansu: zbliżenie o co najmniej thresholdUnits do poprzedniego zapisanego dystansu.
// Przy nieskończonym lub NaN dystansie zwraca false i nie zmienia lastDistance.
// Po wykryciu postępu aktualizuje lastDistance.
bool registerDistanceProgress(float& lastDistance, float distance, float thresholdUnits = 20.0f);

// Postęp zdrowia celu: spadek HP względem poprzedniej obserwacji.
bool isTargetHealthProgress(int previousTargetHealth, int currentTargetHealth);

// Rekord obrażenia z rejestru combatDamageHistory, ograniczony do pól potrzebnych kontrolerowi.
struct DamageRecord {
    std::uint64_t eventId = 0;
    std::string victimVobId;
    std::optional<std::string> attackerVobId;  // brak = atak bez identyfikowalnego źródła
    int actualHpLoss = 0;
};

// Wynik przejścia po rejestrze obrażeń.
struct HitScan {
    int newHits = 0;                 // trafienia gracza w cel od ostatnio przetworzonego eventId
    std::uint64_t lastEventId = 0;   // nowy znacznik: nextEventId - 1, jak w silniku
};

// Zlicza trafienia gracza w cel. Rekordy o eventId <= lastSeenEventId są pomijane.
// nextEventId to wartość licznika zdarzeń po ostatnim wpisie (nextCombatDamageEventId w silniku).
HitScan scanPlayerHits(const DamageRecord* records, std::size_t count,
                       std::uint64_t lastSeenEventId, std::uint64_t nextEventId,
                       const std::string& targetVobId, const std::string& playerVobId);

}  // namespace devbridge::combat
