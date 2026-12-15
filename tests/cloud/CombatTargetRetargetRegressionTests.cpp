// Focused regression for live target selection when the stored focus is gone.
#include "combat/CombatTactics.hpp"

#include <cstdio>
#include <vector>

using namespace devbridge::combat;

int main() {
    std::vector<TargetCandidate> candidates(2);
    candidates[0].id = "dead-focus";
    candidates[0].alive = false;
    candidates[1].id = "live-threat";
    candidates[1].alive = true;
    candidates[1].distance = 700.0f;
    candidates[1].targetsPlayer = true;
    // A direct enemy link is accepted by the runtime threat pool even when the
    // engine's separate IsHostile(player) result is false (e.g. scripted guards).
    candidates[1].hostileToPlayer = false;
    const TargetSelection recovered = selectTarget(candidates, -1, 10000, 0);
    if (recovered.index != 1 || !recovered.switched || recovered.reason != "current_unavailable") {
        std::fprintf(stderr, "FAIL: missing focus did not recover to a live threat\n");
        return 1;
    }
    const TargetSelection recoveredFromOutOfRange = selectTarget(candidates, 99, 10000, 0);
    if (recoveredFromOutOfRange.index != 1 || !recoveredFromOutOfRange.switched ||
        recoveredFromOutOfRange.reason != "current_unavailable") {
        std::fprintf(stderr, "FAIL: out-of-range focus did not recover to a live threat\n");
        return 1;
    }
    candidates[1].targetsPlayer = false;
    candidates[1].hostileToPlayer = true;
    const TargetSelection recoveredFromHostility = selectTarget(candidates, -1, 10000, 0);
    if (recoveredFromHostility.index != 1 || !recoveredFromHostility.switched ||
        recoveredFromHostility.reason != "current_unavailable") {
        std::fprintf(stderr, "FAIL: engine-hostile target did not recover after focus loss\n");
        return 1;
    }
    std::puts("Combat target recovery regression tests: 3 checks, 0 failures");
    return 0;
}
