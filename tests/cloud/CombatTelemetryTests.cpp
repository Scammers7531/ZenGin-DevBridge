#include "combat/CombatTelemetry.hpp"

#include <cstdio>

using namespace devbridge::combat;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
Observation obs(std::uint64_t t, FightMoveKind pm, FightMoveKind tm, int hp, int hits) {
    Observation o; o.nowMs = t; o.playerMove = pm; o.targetMove = tm; o.playerHealth = hp; o.confirmedHits = hits; return o;
}
}  // namespace

int main() {
    {   // atak z trafieniem
        CombatTelemetry t;
        check(t.recordDecision(0, Action::Attack, "in_range", obs(0, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0)), "attack recorded");
        check(t.observe(obs(100, FightMoveKind::Windup, FightMoveKind::Idle, 100, 0)).empty(), "attack still open during windup");
        const auto r = t.observe(obs(300, FightMoveKind::Strike, FightMoveKind::Idle, 100, 1));
        check(r.size() == 1 && r[0].result == "hit_confirmed" && r[0].hitsConfirmed == 1 && r[0].inputAnimationObserved, "attack hit confirmed");
        check(t.counts().at("attack:hit_confirmed") == 1, "count tracked");
    }
    {   // atak bez animacji
        CombatTelemetry t;
        t.recordDecision(0, Action::Attack, "x", obs(0, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        check(t.observe(obs(1000, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0)).empty(), "not resolved before window");
        const auto r = t.observe(obs(1600, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        check(r.size() == 1 && r[0].result == "no_animation" && !r[0].inputAnimationObserved, "no animation after input");
    }
    {   // animacja bez trafienia
        CombatTelemetry t;
        t.recordDecision(0, Action::ComboAttack, "x", obs(0, FightMoveKind::ComboWindow, FightMoveKind::Idle, 100, 0));
        t.observe(obs(200, FightMoveKind::Strike, FightMoveKind::Idle, 100, 0));
        const auto r = t.observe(obs(1500, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        check(r.size() == 1 && r[0].result == "animation_no_hit", "animation without hit");
    }
    {   // blok bez obrażeń przy ataku wroga
        CombatTelemetry t;
        t.recordDecision(0, Action::Block, "incoming", obs(0, FightMoveKind::Idle, FightMoveKind::Windup, 100, 0));
        t.observe(obs(200, FightMoveKind::Parade, FightMoveKind::Strike, 100, 0));
        const auto r = t.observe(obs(1500, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        check(r.size() == 1 && r[0].result == "block_no_damage" && r[0].enemyAttackObserved && r[0].damageTaken == 0, "block without damage");
        check(r[0].inference.find("cannot be measured") != std::string::npos, "block inference states its limit");
    }
    {   // blok z obrażeniami
        CombatTelemetry t;
        t.recordDecision(0, Action::Block, "incoming", obs(0, FightMoveKind::Idle, FightMoveKind::Strike, 100, 0));
        t.observe(obs(200, FightMoveKind::Parade, FightMoveKind::Strike, 90, 0));
        const auto r = t.observe(obs(1500, FightMoveKind::Idle, FightMoveKind::Idle, 90, 0));
        check(r.size() == 1 && r[0].result == "block_damage_taken" && r[0].damageTaken == 10, "block with damage");
    }
    {   // blok bez parady
        CombatTelemetry t;
        t.recordDecision(0, Action::Block, "incoming", obs(0, FightMoveKind::Idle, FightMoveKind::Strike, 100, 0));
        const auto r = t.observe(obs(1500, FightMoveKind::Idle, FightMoveKind::Idle, 80, 0));
        check(r.size() == 1 && r[0].result == "block_not_observed_damage_taken", "block not observed");
    }
    {   // unik: bez obrażeń przy zagrożeniu i trafiony
        CombatTelemetry t;
        t.recordDecision(0, Action::Dodge, "beast", obs(0, FightMoveKind::Idle, FightMoveKind::Windup, 100, 0));
        auto r = t.observe(obs(1000, FightMoveKind::Locomotion, FightMoveKind::Recovery, 100, 0));
        check(r.empty(), "dodge window is 1500 ms by default");
        r = t.observe(obs(1500, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        check(r.size() == 1 && r[0].result == "no_damage_during_threat", "dodge without damage while threatened");
        check(r[0].inference.find("not proven") != std::string::npos, "dodge inference is honest");
        t.recordDecision(2000, Action::Dodge, "beast", obs(2000, FightMoveKind::Idle, FightMoveKind::Windup, 100, 0));
        r = t.observe(obs(3500, FightMoveKind::Idle, FightMoveKind::Idle, 70, 0));
        check(r.size() == 1 && r[0].result == "hit_despite_evasion" && r[0].damageTaken == 30, "dodge hit anyway");
        check(t.totalDamageTaken() == 30 && t.totalDecisions() == 2, "totals");
    }
    {   // ruch bez zagrożenia
        CombatTelemetry t;
        t.recordDecision(0, Action::StrafeLeft, "deadlock", obs(0, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        const auto r = t.observe(obs(1500, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        check(r.size() == 1 && r[0].result == "movement_only", "strafe without threat");
    }
    {   // pomijanie Wait/Approach i drugiej decyzji przy otwartej
        CombatTelemetry t;
        check(!t.recordDecision(0, Action::Wait, "w", Observation{}), "wait is not tracked");
        check(!t.recordDecision(0, Action::Approach, "a", Observation{}), "approach is not tracked");
        check(t.recordDecision(0, Action::Attack, "a", Observation{}), "first decision recorded");
        check(!t.recordDecision(10, Action::Block, "b", Observation{}), "second decision ignored while open");
        check(t.totalDecisions() == 1, "only one decision counted");
    }
    {   // przerwanie na koniec walki
        CombatTelemetry t;
        t.recordDecision(0, Action::Dodge, "x", obs(0, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        const auto r = t.finish(obs(200, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        check(r.size() == 1 && r[0].result == "interrupted", "finish interrupts open decision");
        check(t.finish(obs(300, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0)).empty(), "finish with nothing open");
    }
    {   // historia ograniczona do 8
        CombatTelemetry t(10);
        for (int i = 0; i < 12; ++i) {
            t.recordDecision(i * 100, Action::Dodge, "x", obs(i * 100, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
            t.observe(obs(i * 100 + 20, FightMoveKind::Idle, FightMoveKind::Idle, 100, 0));
        }
        check(t.recent().size() == 8 && t.counts().at("dodge:movement_only") == 12, "recent ring is bounded, counts are not");
    }
    std::printf("CombatTelemetry tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
