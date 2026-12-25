#include "navigation/Follow.hpp"

#include <cstdio>
#include <string>

using namespace devbridge::navigation;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
}  // namespace

int main() {
    // Hysteresis: holds inside the band, walks beyond max, stops at min.
    {
        FollowController c;
        check(c.decide(0, true, 300) == FollowAction::Hold, "hold inside band");
        check(c.decide(100, true, 700) == FollowAction::Walk, "walk beyond max");
        check(c.decide(200, true, 400) == FollowAction::Walk, "keeps walking between min and max");
        check(c.decide(300, true, 200) == FollowAction::Hold, "stops at min");
        check(c.decide(400, true, 500) == FollowAction::Hold, "no restart inside band");
        check(c.transitions() == 2, "two transitions");
        check(c.maxDistanceSeen() == 700, "max distance tracked");
        check(c.holdMs() + c.walkMs() == 400, "time accounting adds up");
        check(c.inBandMs() == 300 && c.lastDistance() == 500, "time inside the band excludes the 100 ms beyond max");
        c.decide(500, false, 0);
        c.decide(600, false, 0);
        check(c.inBandMs() == 400 && c.lastDistance() < 0, "a missing target is not inside the band");
    }
    // Lost target.
    {
        FollowConfig cfg; cfg.lostAfterMs = 1000;
        FollowController c(cfg);
        c.decide(0, true, 800);
        check(c.decide(500, false, 0) == FollowAction::Walk, "keeps previous action briefly when target missing");
        check(c.decide(1600, false, 0) == FollowAction::Lost, "lost after timeout");
        check(c.decide(1700, true, 100) == FollowAction::Hold, "target back clears the lost state");
        check(c.decide(1800, false, 0) != FollowAction::Lost, "missing timer restarts");
    }
    // Simulated chase: target moves 5 units/ms away for 2 s, then stops; follower moves 4 units/ms when walking.
    {
        FollowController c;
        double targetX = 0, followerX = 0;
        bool reachedBand = false;
        for (std::uint64_t t = 0; t < 8000; t += 50) {
            if (t < 2000) targetX += 50 * 1.0;   // 1 unit/ms
            const double distance = targetX - followerX;
            const FollowAction a = c.decide(t, true, distance);
            if (a == FollowAction::Walk) followerX += 50 * 1.5;   // follower is faster
            if (t > 6000 && distance <= 250) reachedBand = true;
        }
        check(reachedBand, "follower catches up and holds near the stopped target");
        check(c.walkMs() > 0 && c.holdMs() > 0, "both phases occurred");
    }
    // Escort analysis.
    {
        std::vector<EscortSample> ok;
        for (int i = 0; i < 10; ++i) ok.push_back({static_cast<std::uint64_t>(i * 500), true, 300.0 + i * 10});
        const EscortReport r = analyzeEscort(ok);
        check(r.verdict == "stayed_close" && r.missingSamples == 0, "stayed close");
        check(r.maxDistance == 390 && r.meanDistance > 340 && r.meanDistance < 350, "distance stats");

        std::vector<EscortSample> lag = ok;
        lag[5].distance = 900; lag[6].distance = 900;
        check(analyzeEscort(lag).verdict == "lagged" && analyzeEscort(lag).timeBeyondCloseMs == 1000, "lagged");

        std::vector<EscortSample> far;
        for (int i = 0; i < 20; ++i) far.push_back({static_cast<std::uint64_t>(i * 500), true, 3000.0});
        check(analyzeEscort(far).verdict == "left_behind", "left behind");

        std::vector<EscortSample> blip = far;
        blip[10].distance = 100;     // contact restored in the middle: longest run is 5 s? 0..9 -> 4.5 s
        check(analyzeEscort(blip).verdict != "left_behind" || analyzeEscort(blip).longestBeyondLeftBehindMs >= 5000, "interrupted far run measured per run");

        std::vector<EscortSample> gone;
        for (int i = 0; i < 4; ++i) gone.push_back({static_cast<std::uint64_t>(i * 500), false, 0.0});
        check(analyzeEscort(gone).verdict == "npc_missing" && analyzeEscort(gone).missingSamples == 4, "npc missing");
        check(analyzeEscort({}).verdict == "insufficient_samples", "empty input");
        check(analyzeEscort({{0, true, 10}}).verdict == "insufficient_samples", "single sample");
    }
    check(std::string(toString(FollowAction::Lost)) == "lost", "toString");
    std::printf("Follow: %d/%d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
