#include "gameplay/BodyState.hpp"

#include <cstdio>

using namespace devbridge::gameplay;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
}  // namespace

int main() {
    check(describeBodyState(kBsSneak).name == "sneak" && describeBodyState(kBsSneak).category == "locomotion", "sneak");
    check(describeBodyState(kBsJump).category == "airborne", "jump is airborne");
    check(describeBodyState(kBsSwim).category == "water" && describeBodyState(kBsDive).category == "water", "water states");
    check(describeBodyState(kBsClimb).category == "climb", "climb");
    check(describeBodyState(kBsCasting).category == "magic", "casting");
    check(describeBodyState(kBsDead).category == "incapacitated", "dead");
    check(describeBodyState(500).name == "unknown", "unknown base state");
    check(describeBodyState(kBsMax).name == "unknown", "BS_MAX is not a state");

    const BodyStateInfo flagged = describeBodyState(kBsRun | kBsFlagInterruptable | kBsFlagFreeHands);
    check(flagged.baseId == kBsRun && flagged.name == "run" && flagged.interruptable && flagged.freeHands, "flags do not change base state");

    const BodyStateInfo modified = describeBodyState(kBsWalk | kBsModDrunk | kBsModBurning);
    check(modified.baseId == kBsWalk && modified.modifiers.size() == 2, "two modifiers decoded");
    check(modified.modifiers[0] == "drunk" && modified.modifiers[1] == "burning", "modifier order");
    check(describeBodyState(kBsStand).modifiers.empty(), "no modifiers by default");

    check(bodyStateMatchesExpectation(kBsSneak | kBsFlagInterruptable, "sneak"), "expectation ignores flags");
    check(!bodyStateMatchesExpectation(kBsWalk, "sneak"), "walk is not sneak");
    check(!bodyStateMatchesExpectation(kBsWalk, ""), "empty expectation never matches a known state");
    std::printf("BodyState tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
