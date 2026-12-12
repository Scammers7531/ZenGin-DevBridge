#pragma once
// Portable analysis of an NPC's sampled behaviour (position + script AI state).
// No engine dependencies. Everything produced here is a heuristic over samples
// taken by the monitor command; it never proves that an NPC is "stuck".

#include <cstdint>
#include <string>
#include <vector>

namespace devbridge::gameplay {

struct NpcSample {
    std::uint64_t elapsedMs = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    std::string aiState;   // script state function name (may be empty)
    std::string action;    // current action name (may be empty)
    std::string routine;   // routine name (may be empty)
    bool dead = false;
};

struct NpcBehaviorConfig {
    float moveThreshold = 10.0f;            // distance (cm) counted as real movement
    std::uint64_t stationaryMs = 3000;      // stationary window long enough to report
    int cycleRepeats = 3;                   // A->B->A->B... repetitions to report a cycle
};

enum class NpcBehaviorClass {
    Insufficient,
    Dead,
    Moving,
    StationaryStateChanging,
    StationaryStateUnchanged,
    Oscillating,
    StateCycling,
};

struct NpcBehaviorFinding {
    std::string code;
    std::string detail;
    std::string inference;   // always states that this is a heuristic reading
};

struct NpcBehaviorReport {
    NpcBehaviorClass classification = NpcBehaviorClass::Insufficient;
    std::size_t sampleCount = 0;
    float pathLength = 0.0f;
    float netDisplacement = 0.0f;
    std::uint64_t longestStationaryMs = 0;
    int stateChanges = 0;
    int routineChanges = 0;
    int directionReversals = 0;
    std::vector<std::string> distinctStates;
    std::vector<NpcBehaviorFinding> findings;
};

NpcBehaviorReport analyzeNpcBehavior(const std::vector<NpcSample>& samples,
                                     const NpcBehaviorConfig& config = {});
const char* toString(NpcBehaviorClass value);

} // namespace devbridge::gameplay
