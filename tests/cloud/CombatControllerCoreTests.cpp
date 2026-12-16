// Testy jednostkowe przenośnej logiki kontrolera walki (src/combat/CombatControllerCore.*).
// Nie wymagają Gothica ani Union API. Uruchamiane przez tests/cloud/Invoke-CombatCoreTests.sh.

#include "combat/CombatControllerCore.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using namespace devbridge::combat;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool condition, const char* name) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::fprintf(stderr, "FAIL: %s\n", name);
    }
}

TerminalInputs baseInputs() {
    TerminalInputs in;
    in.stopCondition = "target_neutralized";
    in.requiredHits = 3;
    in.playerHealth = 40;
    in.minimumPlayerHealth = 5;
    in.nowMs = 1000;
    in.deadlineMs = 10000;
    in.lastProgressAtMs = 1000;
    in.noProgressLimitMs = 5000;
    return in;
}

void testNoTerminalWhenHealthy() {
    check(evaluateTerminal(baseInputs()) == TerminalReason::None, "healthy state keeps controller running");
}

void testTerminalOrder() {
    // Cel martwy wygrywa z przekroczonym deadline i brakiem postępu.
    TerminalInputs in = baseInputs();
    in.targetDead = true;
    in.nowMs = 20000;
    in.deadlineMs = 10000;
    in.lastProgressAtMs = 0;
    check(evaluateTerminal(in) == TerminalReason::TargetDead, "target_dead has priority");

    // Minimalne HP gracza wygrywa z deadline.
    in = baseInputs();
    in.playerHealth = 5;
    in.nowMs = 20000;
    check(evaluateTerminal(in) == TerminalReason::MinimumPlayerHealthReached, "minimum health before timeout");

    // Deadline wygrywa z brakiem postępu.
    in = baseInputs();
    in.nowMs = 20000;
    in.lastProgressAtMs = 0;
    check(evaluateTerminal(in) == TerminalReason::TimedOut, "timeout before no_progress");
}

void testUnconsciousOnlyForTargetNeutralized() {
    TerminalInputs in = baseInputs();
    in.targetUnconscious = true;
    check(evaluateTerminal(in) == TerminalReason::TargetUnconscious, "unconscious target ends target_neutralized");

    in.stopCondition = "first_hit";
    check(evaluateTerminal(in) == TerminalReason::None, "unconscious target ignored for first_hit");
}

void testHitConditions() {
    TerminalInputs in = baseInputs();
    in.stopCondition = "first_hit";
    in.targetHits = 0;
    check(evaluateTerminal(in) == TerminalReason::None, "first_hit needs one hit");
    in.targetHits = 1;
    check(evaluateTerminal(in) == TerminalReason::FirstHit, "first_hit reached");

    in.stopCondition = "hit_count";
    in.targetHits = 2;
    check(evaluateTerminal(in) == TerminalReason::None, "hit_count below required");
    in.targetHits = 3;
    check(evaluateTerminal(in) == TerminalReason::HitCountReached, "hit_count reached at required");
}

void testNoProgressBoundary() {
    check(!isNoProgress(5999, 1000, 5000), "one ms before limit is not stalled");
    check(isNoProgress(6000, 1000, 5000), "exactly at limit is stalled");
    check(!isNoProgress(500, 1000, 5000), "clock moved backwards is not stalled");
    check(!isNoProgress(10000, 1000, -1), "negative limit disables stall detection");
}

void testDistanceProgress() {
    float last = 100.0f;
    check(!registerDistanceProgress(last, 85.0f, 20.0f) && last == 100.0f, "15 units closer is not progress");
    check(registerDistanceProgress(last, 80.0f, 20.0f) && last == 80.0f, "20 units closer is progress");
    check(!registerDistanceProgress(last, std::numeric_limits<float>::quiet_NaN()) && last == 80.0f,
          "NaN distance ignored");
    check(!registerDistanceProgress(last, std::numeric_limits<float>::infinity()) && last == 80.0f,
          "infinite distance ignored");
    check(!registerDistanceProgress(last, 90.0f) && last == 80.0f, "moving away is not progress");
}

void testHealthProgress() {
    check(isTargetHealthProgress(20, 19), "HP drop is progress");
    check(!isTargetHealthProgress(20, 20), "unchanged HP is not progress");
    check(!isTargetHealthProgress(20, 25), "HP gain is not progress");
}

void testHitScan() {
    const std::string target = "npc-7";
    const std::string player = "hero";
    std::vector<DamageRecord> records = {
        {1, target, std::string("hero"), 10},     // stary wpis, pomijany
        {2, target, std::string("hero"), 0},      // zero obrażeń, brak trafienia
        {3, target, std::string("other"), 12},    // inny atakujący
        {4, "npc-9", std::string("hero"), 12},    // inny cel
        {5, target, std::nullopt, 12},            // brak źródła ataku
        {6, target, std::string("hero"), 7},      // trafienie
        {7, target, std::string("hero"), 3},      // trafienie
    };
    HitScan scan = scanPlayerHits(records.data(), records.size(), 1, 8, target, player);
    check(scan.newHits == 2, "exactly two qualifying hits counted after eventId 1");
    check(scan.lastEventId == 7, "lastEventId is nextEventId - 1");

    HitScan none = scanPlayerHits(records.data(), records.size(), 7, 8, target, player);
    check(none.newHits == 0, "already seen events are not counted again");

    HitScan empty = scanPlayerHits(nullptr, 0, 0, 0, target, player);
    check(empty.newHits == 0 && empty.lastEventId == 0, "empty history yields zero hits and no underflow");
}

void testReasonStrings() {
    check(toReasonString(TerminalReason::TimedOut) == "timed_out", "timed_out string");
    check(toReasonString(TerminalReason::NoProgress) == "no_progress", "no_progress string");
    check(toReasonString(TerminalReason::HitCountReached) == "hit_count_reached", "hit_count_reached string");
    check(isSuccessfulTerminal(TerminalReason::TargetDead), "target_dead is success");
    check(!isSuccessfulTerminal(TerminalReason::TimedOut), "timed_out is failure");
    check(!isSuccessfulTerminal(TerminalReason::NoProgress), "no_progress is failure");
}

}  // namespace

int main() {
    testNoTerminalWhenHealthy();
    testTerminalOrder();
    testUnconsciousOnlyForTargetNeutralized();
    testHitConditions();
    testNoProgressBoundary();
    testDistanceProgress();
    testHealthProgress();
    testHitScan();
    testReasonStrings();
    std::printf("CombatControllerCore tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
