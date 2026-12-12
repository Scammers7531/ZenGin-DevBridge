// ZenGin DevBridge — przenośna telemetria skutków akcji bojowych (etap A uzupełnienia).
//
// Czysta logika bez nagłówków silnika. Adapter karmi ją obserwacjami (ruch gracza i celu,
// zdrowie gracza, liczba potwierdzonych trafień), a ona łączy decyzję kontrolera z tym, co
// faktycznie zaobserwowano po niej. To są obserwacje i wnioski heurystyczne: np. brak obrażeń
// po uniku nie dowodzi, że to unik zapobiegł trafieniu (przeciwnik mógł spudłować), a obrażenia
// po bloku nie mówią, o ile blok je zmniejszył. Pole `inference` opisuje granicę wniosku.

#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "combat/CombatTactics.hpp"

namespace devbridge::combat {

struct Observation {
    std::uint64_t nowMs = 0;
    FightMoveKind playerMove = FightMoveKind::Idle;
    FightMoveKind targetMove = FightMoveKind::Idle;
    int playerHealth = 0;
    int confirmedHits = 0;   // łączna liczba potwierdzonych trafień gracza w cel
};

struct Outcome {
    std::uint64_t decisionId = 0;
    std::string action;      // np. "attack", "block", "dodge"
    std::string reason;      // powód wyboru zwrócony przez decide()
    std::string result;      // np. "hit_confirmed", "block_no_damage"
    std::string inference;   // co wolno z tego wnioskować
    bool inputAnimationObserved = false;  // gracz wszedł w oczekiwaną fazę animacji
    bool enemyAttackObserved = false;     // cel wykonał groźny ruch w oknie
    int damageTaken = 0;                  // spadek zdrowia gracza w oknie
    int hitsConfirmed = 0;
    std::uint64_t startedMs = 0;
    std::uint64_t resolvedMs = 0;
};

class CombatTelemetry {
public:
    explicit CombatTelemetry(std::uint64_t windowMs = 1500) : windowMs_(windowMs) {}
    // Rejestruje decyzję; pomija Wait/Approach i powtórzenie tej samej akcji, gdy poprzednia jest otwarta.
    // Zwraca true, gdy utworzono nowy wpis.
    bool recordDecision(std::uint64_t nowMs, Action action, const std::string& reason, const Observation& at);
    // Aktualizuje otwarty wpis i zwraca rozstrzygnięte wyniki (zwykle 0 lub 1).
    std::vector<Outcome> observe(const Observation& observation);
    // Domyka otwarty wpis na koniec walki jako "interrupted".
    std::vector<Outcome> finish(const Observation& observation);

    const std::map<std::string, int>& counts() const { return counts_; }  // klucz: "akcja:wynik"
    const std::vector<Outcome>& recent() const { return recent_; }       // ostatnie (do 8)
    int totalDecisions() const { return decisions_; }
    int totalDamageTaken() const { return damageTaken_; }

private:
    struct Open {
        std::uint64_t id = 0;
        Action action = Action::Wait;
        std::string reason;
        std::uint64_t startedMs = 0;
        int healthAtStart = 0;
        int hitsAtStart = 0;
        int lowestHealth = 0;
        bool animation = false;
        bool parade = false;
        bool enemyAttack = false;
        bool enemyAttackAtStart = false;
    };
    Outcome resolve(const Open& open, const Observation& now, bool timedOut, bool interrupted);
    void remember(const Outcome& outcome);

    std::uint64_t windowMs_;
    bool hasOpen_ = false;
    Open open_;
    std::uint64_t nextId_ = 1;
    int decisions_ = 0;
    int damageTaken_ = 0;
    std::map<std::string, int> counts_;
    std::vector<Outcome> recent_;
};

}  // namespace devbridge::combat
