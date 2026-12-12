#include "protocol/ConfigCheck.hpp"

#include <cstdio>

using namespace devbridge::protocol;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
}  // namespace

int main() {
    check(editDistance("", "") == 0, "empty distance");
    check(editDistance("abc", "abc") == 0, "equal");
    check(editDistance("abc", "abd") == 1, "substitution");
    check(editDistance("abc", "ab") == 1, "deletion");
    check(editDistance("kitten", "sitting") == 3, "classic");

    check(checkConfigKeys({}).empty(), "no keys");
    check(checkConfigKeys({"config_version", "allow_player_control", "scenario_dispatch"}).empty(), "known keys accepted");
    auto w = checkConfigKeys({"allow_player_contol"});
    check(w.size() == 1 && w[0].code == "unknown_key" && w[0].suggestion == "allow_player_control", "typo suggests the right key");
    w = checkConfigKeys({"allow_combat_controll", "something_totally_different_here"});
    check(w.size() == 2 && w[0].suggestion == "allow_combat_control", "second typo");
    check(w[1].suggestion.empty(), "unrelated key gets no suggestion");
    w = checkConfigKeys({"x"});
    check(w.size() == 1 && w[0].suggestion.empty(), "very short key gets no suggestion");
    check(checkConfigKeys({"Allow_Player_Control"}).size() == 1, "keys are case sensitive");
    bool allSnake = true;
    for (const auto& key : knownConfigKeys())
        for (char c : key) if (!((c >= 'a' && c <= 'z') || c == '_')) allSnake = false;
    check(allSnake, "known keys are snake_case");

    std::printf("ConfigCheck: %d/%d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
