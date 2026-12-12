#include "gameplay/NpcBehavior.hpp"

#include <cstdio>
#include <string>

using namespace devbridge::gameplay;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
NpcSample S(std::uint64_t t, float x, float y, const char* state = "A", const char* routine = "R") {
    NpcSample s; s.elapsedMs = t; s.x = x; s.y = y; s.aiState = state; s.routine = routine; return s;
}
bool hasFinding(const NpcBehaviorReport& r, const std::string& code) {
    for (const auto& f : r.findings) if (f.code == code) return true;
    return false;
}
}  // namespace

int main() {
    check(analyzeNpcBehavior({}).classification == NpcBehaviorClass::Insufficient, "empty");
    check(analyzeNpcBehavior({S(0, 0, 0)}).classification == NpcBehaviorClass::Insufficient, "one sample");

    // Walks in a straight line.
    std::vector<NpcSample> walk;
    for (int i = 0; i < 10; ++i) walk.push_back(S(i * 500, i * 50.0f, 0));
    NpcBehaviorReport r = analyzeNpcBehavior(walk);
    check(r.classification == NpcBehaviorClass::Moving, "walk is moving");
    check(r.pathLength > 440.0f && r.pathLength < 460.0f, "path length");
    check(r.netDisplacement > 440.0f, "net displacement");
    check(r.directionReversals == 0, "no reversals on straight line");
    check(hasFinding(r, "moving_without_state_change"), "moving without state change noted");

    // Standing still with unchanged state for 5 s.
    std::vector<NpcSample> idle;
    for (int i = 0; i < 11; ++i) idle.push_back(S(i * 500, 100.0f + (i % 2), 0));
    r = analyzeNpcBehavior(idle);
    check(r.classification == NpcBehaviorClass::StationaryStateUnchanged, "idle unchanged");
    check(hasFinding(r, "no_movement_state_unchanged"), "idle finding present");
    check(r.findings[0].inference.find("heuristic") != std::string::npos, "inference marks heuristic");
    check(r.longestStationaryMs == 5000, "stationary window 5000 ms");

    // Idle but short: no finding.
    r = analyzeNpcBehavior({S(0, 0, 0), S(500, 1, 0), S(1000, 0, 0)});
    check(r.classification == NpcBehaviorClass::StationaryStateUnchanged && !hasFinding(r, "no_movement_state_unchanged"),
          "short idle has no finding");

    // Stationary but state changes.
    r = analyzeNpcBehavior({S(0, 0, 0, "A"), S(1000, 0, 0, "B"), S(2000, 0, 0, "C")});
    check(r.classification == NpcBehaviorClass::StationaryStateChanging && r.stateChanges == 2, "state changes counted");
    check(r.distinctStates.size() == 3, "distinct states");

    // State cycling A,B,A,B,A,B.
    std::vector<NpcSample> cyc;
    for (int i = 0; i < 8; ++i) cyc.push_back(S(i * 300, 0, 0, i % 2 ? "B" : "A"));
    r = analyzeNpcBehavior(cyc);
    check(r.classification == NpcBehaviorClass::StateCycling && hasFinding(r, "state_cycling"), "cycle detected");
    NpcBehaviorConfig tight; tight.cycleRepeats = 5;
    check(analyzeNpcBehavior(cyc, tight).classification != NpcBehaviorClass::StateCycling, "cycle threshold configurable");

    // Cycle is not reported for a linear A,B,C,D sequence.
    std::vector<NpcSample> lin;
    const char* names[] = {"A", "B", "C", "D", "E", "F", "G", "H"};
    for (int i = 0; i < 8; ++i) lin.push_back(S(i * 300, 0, 0, names[i]));
    check(analyzeNpcBehavior(lin).classification != NpcBehaviorClass::StateCycling, "linear sequence no cycle");

    // Oscillation back and forth.
    std::vector<NpcSample> osc;
    for (int i = 0; i < 10; ++i) osc.push_back(S(i * 300, (i % 2) ? 60.0f : 0.0f, 0));
    r = analyzeNpcBehavior(osc);
    check(r.classification == NpcBehaviorClass::Oscillating && hasFinding(r, "position_oscillation"), "oscillation");
    check(r.directionReversals >= 3, "reversals counted");

    // Patrol along a line and back (few reversals) is not oscillation.
    std::vector<NpcSample> patrol;
    for (int i = 0; i < 6; ++i) patrol.push_back(S(i * 500, i * 100.0f, 0));
    for (int i = 5; i >= 0; --i) patrol.push_back(S((11 - i) * 500, i * 100.0f, 0));
    r = analyzeNpcBehavior(patrol);
    check(r.classification == NpcBehaviorClass::Moving, "single turnaround stays moving");

    // Dead.
    std::vector<NpcSample> dead = {S(0, 0, 0), S(500, 0, 0)};
    dead.back().dead = true;
    check(analyzeNpcBehavior(dead).classification == NpcBehaviorClass::Dead, "dead");

    // Routine change.
    r = analyzeNpcBehavior({S(0, 0, 0, "A", "R1"), S(500, 200, 0, "A", "R2")});
    check(r.routineChanges == 1 && hasFinding(r, "routine_changed"), "routine change");

    // Stationary window inside movement.
    std::vector<NpcSample> mixed;
    for (int i = 0; i < 4; ++i) mixed.push_back(S(i * 500, i * 100.0f, 0));
    for (int i = 4; i < 12; ++i) mixed.push_back(S(i * 500, 300.0f, 0));
    for (int i = 12; i < 15; ++i) mixed.push_back(S(i * 500, 300.0f + (i - 11) * 100.0f, 0));
    r = analyzeNpcBehavior(mixed);
    check(r.longestStationaryMs >= 3500 && hasFinding(r, "stationary_window"), "stationary window inside movement");

    check(std::string(toString(NpcBehaviorClass::Oscillating)) == "oscillating", "toString");
    check(std::string(toString(NpcBehaviorClass::Insufficient)) == "insufficient_samples", "toString insufficient");

    std::printf("NpcBehavior: %d/%d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
