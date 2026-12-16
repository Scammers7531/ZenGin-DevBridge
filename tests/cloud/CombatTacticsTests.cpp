// Testy jednostkowe warstwy taktycznej walki (src/combat/CombatTactics.*).

#include "combat/CombatTactics.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using namespace devbridge::combat;

namespace {
int g_failures = 0;
int g_checks = 0;
void check(bool condition, const char* name) {
    ++g_checks;
    if (!condition) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}

TacticalInput baseInput() {
    TacticalInput in;
    in.nowMs = 10000;
    in.distance = 120.0f;
    in.fightRange = 150;
    in.playerHealth = 40;
    in.profile = profileFor(WeaponClass::OneHanded, EnemyClass::Humanoid);
    return in;
}

void testPhases() {
    check(attackPhaseOf(FightMoveKind::Windup) == AttackPhase::Windup, "windup phase");
    check(attackPhaseOf(FightMoveKind::Strike) == AttackPhase::Strike, "strike phase");
    check(attackPhaseOf(FightMoveKind::ComboWindow) == AttackPhase::Recovery, "combo window is recovery");
    check(attackPhaseOf(FightMoveKind::Recovery) == AttackPhase::Recovery, "recovery phase");
    check(attackPhaseOf(FightMoveKind::Idle) == AttackPhase::None, "idle has no phase");
    check(isThreatening(FightMoveKind::Windup) && isThreatening(FightMoveKind::Strike), "windup and strike threaten");
    check(!isThreatening(FightMoveKind::Recovery) && !isThreatening(FightMoveKind::Parade), "recovery does not threaten");
    check(isBusyMove(FightMoveKind::ComboWindow) && !isBusyMove(FightMoveKind::Idle), "busy moves");
}

void testDistanceBands() {
    check(classifyDistance(300.0f, 150) == DistanceBand::Approach, "far is approach");
    check(classifyDistance(200.0f, 150) == DistanceBand::InRange, "within margin is in range");
    check(classifyDistance(201.0f, 150) == DistanceBand::Approach, "just past margin approaches");
    check(classifyDistance(30.0f, 150) == DistanceBand::TooClose, "very close is too close");
    check(classifyDistance(std::numeric_limits<float>::quiet_NaN(), 150) == DistanceBand::Approach, "NaN approaches");
    check(classifyDistance(100.0f, 0) == DistanceBand::Approach, "zero range does not divide or crash");
}

void testBasicDecisions() {
    TacticalInput in = baseInput();
    check(decide(in).action == Action::Attack, "idle target in range is attacked");
    in.weaponReady = false;
    check(decide(in).action == Action::Wait, "no weapon waits");
    in = baseInput(); in.distance = 400.0f;
    check(decide(in).action == Action::Approach, "far target approaches");
    in = baseInput(); in.fightRange = 110; in.distance = 110.9f;
    check(decide(in).action == Action::Attack, "attack envelope accepts the observed extended melee reach");
    in.distance = 220.1f;
    check(decide(in).action == Action::Approach, "target beyond extended attack envelope approaches");
}

void testDefence() {
    TacticalInput in = baseInput();
    in.targetMove = FightMoveKind::Windup;
    check(decide(in).action == Action::Block, "windup gets a block independently of the player's attack count");
    in.targetCanBeParried = false;
    check(decide(in).action == Action::Block, "closed live parade window does not reclassify the attack");
    in.options.allowDodge = false;
    check(decide(in).action == Action::Block, "humanoid still blocks when dodge is disabled");
    in.targetCanBeParried = true; in.options.allowDodge = true; in.guardActive = true;
    check(decide(in).action == Action::Wait, "active guard suppresses duplicate defense during the same target attack cycle");
    in.guardActive = false;
    check(decide(in).action == Action::Block, "a later independent target attack cycle can trigger defense without another player attack");
    in.options.allowBlock = false;
    check(decide(in).action == Action::Wait, "disabled block waits");

    in = baseInput(); in.fightRange = 110; in.distance = 260; in.threatRange = 300;
    in.targetMove = FightMoveKind::Strike; in.targetCanBeParried = false;
    check(decide(in).action == Action::Block, "humanoid strike blocks within target threat range");
    in.distance = 320;
    check(decide(in).action == Action::Approach, "adaptive does not dodge beyond the threat range");

    in = baseInput();
    in.targetMove = FightMoveKind::Strike;
    in.profile = profileFor(WeaponClass::OneHanded, EnemyClass::Beast);
    check(decide(in).action == Action::Dodge, "beast attack prefers dodge");
    in.options.allowDodge = false;
    check(decide(in).action == Action::Block, "dodge disabled falls back to block");
    in = baseInput(); in.targetMove = FightMoveKind::Strike;
    in.profile.lowHealthThreshold = 10; in.playerHealth = 8;
    check(decide(in).action == Action::Retreat, "low health under threat retreats");
    in.options.allowRetreat = false;
    check(decide(in).action == Action::Block, "retreat disabled blocks instead");
}

void testComboAndCounter() {
    TacticalInput in = baseInput();
    in.playerMove = FightMoveKind::ComboWindow; in.comboStep = 1;
    check(decide(in).action == Action::ComboAttack, "combo window continues chain");
    in.distance = 151.0f; in.fightRange = 110;
    check(decide(in).action == Action::Wait, "combo does not submit outside attack reach");
    in.distance = 110.0f;
    check(decide(in).action == Action::ComboAttack, "combo is allowed at attack reach");
    in.comboStep = 2;
    check(decide(in).action == Action::Wait, "combo limit respected");
    in = baseInput(); in.playerMove = FightMoveKind::ComboWindow;
    in.profile = profileFor(WeaponClass::TwoHanded, EnemyClass::Humanoid); in.comboStep = 1;
    check(decide(in).action == Action::Wait, "two-handed profile limits combo to one");
    in = baseInput(); in.playerMove = FightMoveKind::Recovery;
    check(decide(in).action == Action::Wait, "player recovery waits");

    in = baseInput();
    in.targetMove = FightMoveKind::Recovery;
    check(decide(in).action == Action::Counterattack, "exposed recovery can be countered without a previous successful block");
    in.targetMove = FightMoveKind::Stumble;
    check(decide(in).action == Action::Counterattack, "an exposed stumble is a counter opportunity");
    in.guardActive = true;
    check(decide(in).action == Action::Wait, "an active guard prevents starting a counter concurrently");
    in.guardActive = false; in.options.allowCounterattack = false;
    check(decide(in).action == Action::Attack, "counter disabled attacks normally");
}

void testRepositioning() {
    TacticalInput in = baseInput(); in.distance = 180.0f;
    in.deadlockLevel = 1; in.strafeSide = -1;
    check(decide(in).action == Action::StrafeLeft, "deadlock level 1 strafes left");
    in.strafeSide = 1;
    check(decide(in).action == Action::StrafeRight, "deadlock level 1 strafes right");
    in.deadlockLevel = 2;
    check(decide(in).action == Action::Retreat, "deadlock level 2 retreats");
    in.options.allowRetreat = false;
    check(decide(in).action == Action::StrafeRight || decide(in).action == Action::Attack, "retreat disabled degrades safely");
    in = baseInput(); in.fightRange = 110; in.profile.attackRangeMargin = 110; in.distance = 90.0f;
    check(decide(in).action == Action::Attack, "native melee range attacks instead of circling inside extended range");
    in.deadlockLevel = 2;
    check(decide(in).action == Action::Attack, "close-range attack takes priority over deadlock retreat");
    in = baseInput(); in.distance = 30.0f; in.profile = profileFor(WeaponClass::Ranged, EnemyClass::Other);
    check(decide(in).action == Action::Attack, "close target is attacked and engine resolves ranged reach");
}

void testTargetSelection() {
    std::vector<TargetCandidate> c(3);
    c[0].id = "a"; c[0].distance = 1000; c[0].health = 50;
    c[1].id = "b"; c[1].distance = 200; c[1].health = 50;
    c[2].id = "c"; c[2].distance = 100; c[2].health = 50;
    TargetSelection s = selectTarget(c, 0, 10000, 0);
    check(s.index == 2 && s.switched, "much closer target wins over current");
    s = selectTarget(c, 2, 10000, 0);
    check(s.index == 2 && !s.switched, "best current target kept");
    s = selectTarget(c, 0, 10000, 9500);
    check(s.index == 0 && !s.switched && s.reason == "switch_cooldown", "cooldown blocks switch");
    c[1].distance = 290;
    s = selectTarget(c, 0, 10000, 0);
    check(s.index == 2, "still switches to far better target");
    c[0].distance = 300; c[2].distance = 290; c[1].distance = 280;
    s = selectTarget(c, 0, 10000, 0);
    check(s.index == 0 && !s.switched, "small advantage does not cause flapping");
    c[0].alive = false;
    s = selectTarget(c, 0, 10000, 9900);
    check(s.index != 0 && s.switched, "dead current target is replaced despite cooldown");
    c[1].alive = false; c[2].alive = false;
    s = selectTarget(c, 0, 10000, 0);
    check(s.index == -1 && s.reason == "no_alive_targets", "no living targets");
    std::vector<TargetCandidate> empty;
    check(selectTarget(empty, -1, 0, 0).index == -1, "empty candidates");
    c[0].alive = true;
    s = selectTarget(c, 99, 10000, 0);
    check(s.index >= 0 && s.index < static_cast<int>(c.size()) && s.switched &&
          s.reason == "current_unavailable", "out-of-range stale focus selects a live replacement");

    TargetCandidate attacker; attacker.distance = 200; attacker.targetsPlayer = true; attacker.move = FightMoveKind::Windup; attacker.health = 50;
    TargetCandidate idle; idle.distance = 120; idle.health = 50;
    check(targetScore(attacker) < targetScore(idle), "threatening attacker preferred over closer idle enemy");
}

void testAdaptiveRetargetPolicy() {
    check(!shouldKeepAdaptiveGuard(false, false),
          "no pending guard does not hold a live focus");
    check(shouldKeepAdaptiveGuard(true, false),
          "pending guard stays on its still-valid focus");
    check(!shouldKeepAdaptiveGuard(true, true),
          "pending guard is released when its focus is unavailable");
    check(!shouldKeepAdaptiveGuard(false, true),
          "unavailable focus retargets immediately without a pending guard");

    check(shouldPromoteAdaptiveDefendToParade(true, true, true, true, false),
          "adaptive defend overlay is replaced when ZenGin opens a live parade window");
    check(!shouldPromoteAdaptiveDefendToParade(true, true, false, true, false),
          "do not send native parade before CanParade opens");
    check(!shouldPromoteAdaptiveDefendToParade(false, true, true, true, false),
          "legacy guard behavior is unchanged");
    check(!shouldPromoteAdaptiveDefendToParade(true, false, true, true, false),
          "do not promote outside an active guard attempt");
    check(!shouldPromoteAdaptiveDefendToParade(true, true, true, false, false),
          "do not replace a message that is no longer a queued defend overlay");
    check(!shouldPromoteAdaptiveDefendToParade(true, true, true, true, true),
          "do not duplicate a native parade already submitted for this attack cycle");

    check(shouldDodgeOutsideGuardRange(true, true, false, false, true),
          "dodge an incoming strike when the native parade window is closed outside guard range");
    check(!shouldDodgeOutsideGuardRange(true, true, false, true, true),
          "keep the defend overlay while still inside guard range and wait for CanParade");
    check(!shouldDodgeOutsideGuardRange(true, true, true, false, true),
          "do not replace an already-open native parade window with a dodge");
    check(!shouldDodgeOutsideGuardRange(true, false, false, false, true),
          "do not dodge outside guard range without an incoming attack");
    check(!shouldDodgeOutsideGuardRange(true, true, false, false, false),
          "respect the caller's dodge-disabled setting");

    check(!isPlayerParadeEffectAttributableToDefense(false, false, false, false, true),
          "opponent parade during the player's attack is not counted as player defense");
    check(!isPlayerParadeEffectAttributableToDefense(false, false, false, false, false),
          "parade callback without player defensive state is not attributed to player defense");
    check(isPlayerParadeEffectAttributableToDefense(true, false, true, false, false),
          "parade callback during observed player defending state is attributed");
    check(isPlayerParadeEffectAttributableToDefense(false, true, false, false, false),
          "player parade move before callback is sufficient defensive attribution");
    check(isPlayerParadeEffectAttributableToDefense(false, false, false, true, false),
          "player parade move after callback is sufficient defensive attribution");
    check(!isPlayerParadeEffectAttributableToDefense(true, false, true, false, true),
          "opponent parade prevents attributing a simultaneous effect to player defense");

    check(isAdaptiveThreatToPlayer(true, false),
          "engine hostility alone qualifies a threat");
    check(isAdaptiveThreatToPlayer(false, true),
          "enemy link to player qualifies even when IsHostile is false");
    check(!isAdaptiveThreatToPlayer(false, false),
          "NPC with neither hostility nor enemy link is not a threat");

    TargetCandidate candidate;
    candidate.id = "scripted-attacker";
    candidate.alive = true;
    candidate.hostileToPlayer = false;
    candidate.targetsPlayer = true;
    check(isAdaptiveThreatToPlayer(candidate.hostileToPlayer, candidate.targetsPlayer),
          "retarget candidate uses the shared hostility-or-enemy-link rule");
}

void testDeadlock() {
    DeadlockDetector d(1000);
    check(d.observe(0, 0, 40, 20, 100.0f) == 0, "first observation initializes");
    check(d.observe(999, 0, 40, 20, 100.0f) == 0, "inside window no escalation");
    check(d.observe(1000, 0, 40, 20, 105.0f) == 1, "first window escalates to 1");
    check(d.observe(1500, 0, 40, 20, 100.0f) == 1, "level stays inside next window");
    check(d.observe(2000, 0, 40, 20, 100.0f) == 2, "second window escalates to 2");
    check(d.observe(3000, 0, 40, 20, 100.0f) == 2, "level capped at 2");
    check(d.observe(3100, 0, 40, 19, 100.0f) == 0, "target HP change resets");
    d.observe(4200, 0, 40, 19, 100.0f);
    check(d.level() == 1, "escalation restarts after reset");
    check(d.observe(4300, 0, 40, 19, 60.0f) == 0, "meaningful approach resets deadlock");
    check(d.observe(4400, 1, 40, 19, 60.0f) == 0, "hit resets");
    DeadlockDetector back(1000);
    back.observe(5000, 0, 1, 1, 10.0f);
    check(back.observe(100, 0, 1, 1, 10.0f) == 0, "clock moved backwards does not escalate");
}

void testStrings() {
    check(toString(Action::StrafeLeft) == "strafe_left", "action string");
    check(toString(FightMoveKind::ComboWindow) == "combo_window", "move string");
}
}  // namespace

int main() {
    testPhases(); testDistanceBands(); testBasicDecisions(); testDefence();
    testComboAndCounter(); testRepositioning(); testTargetSelection(); testAdaptiveRetargetPolicy();
    testDeadlock(); testStrings();
    std::printf("CombatTactics tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
