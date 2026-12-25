#pragma once
// Portable follow / escort logic.
//  - FollowController: decides whether the player should walk or hold while following a moving
//    target (hysteresis band, lost-target timeout).
//  - analyzeEscort: summarises sampled distances between an escorted NPC and the player.
// No engine dependencies. Escort analysis only observes; it never commands an NPC.

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace devbridge::navigation {

struct FollowConfig {
    double minDistance = 250.0;        // walking stops when the distance drops to this value
    double maxDistance = 600.0;        // walking starts when the distance exceeds this value
    std::uint64_t lostAfterMs = 5000;  // target missing for this long: lost
};

enum class FollowAction { Hold, Walk, Lost };
const char* toString(FollowAction action);

class FollowController {
public:
    explicit FollowController(FollowConfig config = {}) : config_(config) {}
    FollowAction decide(std::uint64_t nowMs, bool targetPresent, double distance);
    std::uint64_t walkMs() const { return walkMs_; }
    std::uint64_t holdMs() const { return holdMs_; }
    int transitions() const { return transitions_; }
    double maxDistanceSeen() const { return maxDistance_; }
    // Time during which the last observed distance did not exceed maxDistance.
    std::uint64_t inBandMs() const { return inBandMs_; }
    double lastDistance() const { return lastDistance_; }

private:
    FollowConfig config_;
    bool walking_ = false;
    bool started_ = false;
    std::uint64_t lastMs_ = 0;
    std::uint64_t missingSinceMs_ = 0;
    bool missing_ = false;
    std::uint64_t walkMs_ = 0, holdMs_ = 0, inBandMs_ = 0;
    double lastDistance_ = -1.0;         // negative: the target was not observed
    int transitions_ = 0;
    double maxDistance_ = 0.0;
};

struct EscortSample {
    std::uint64_t elapsedMs = 0;
    bool npcPresent = true;
    double distance = 0.0;   // NPC to player
};

struct EscortConfig {
    double closeDistance = 600.0;    // within this the NPC counts as keeping up
    double leftBehindDistance = 2000.0;
    std::uint64_t leftBehindMs = 5000;  // continuously beyond leftBehindDistance for this long
};

struct EscortReport {
    std::string verdict;             // stayed_close, lagged, left_behind, npc_missing, insufficient_samples
    std::size_t sampleCount = 0;
    double maxDistance = 0.0;
    double meanDistance = 0.0;
    std::uint64_t timeBeyondCloseMs = 0;
    std::uint64_t longestBeyondLeftBehindMs = 0;
    int missingSamples = 0;
};

EscortReport analyzeEscort(const std::vector<EscortSample>& samples, const EscortConfig& config = {});

}  // namespace devbridge::navigation
