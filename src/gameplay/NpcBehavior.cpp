#include "gameplay/NpcBehavior.hpp"

#include <algorithm>
#include <cmath>

namespace devbridge::gameplay {

namespace {

float dist(const NpcSample& a, const NpcSample& b) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void addUnique(std::vector<std::string>& list, const std::string& value) {
    if (value.empty()) return;
    if (std::find(list.begin(), list.end(), value) == list.end()) list.push_back(value);
}

// Detects A,B,A,B... in the sequence of state changes (collapsed consecutive duplicates).
bool hasStateCycle(const std::vector<std::string>& collapsed, int repeats) {
    if (collapsed.size() < static_cast<size_t>(repeats) * 2) return false;
    for (size_t start = 0; start + static_cast<size_t>(repeats) * 2 <= collapsed.size(); ++start) {
        if (collapsed[start] == collapsed[start + 1]) continue;
        bool ok = true;
        for (size_t i = 0; i < static_cast<size_t>(repeats) * 2; ++i)
            if (collapsed[start + i] != collapsed[start + (i % 2)]) { ok = false; break; }
        if (ok) return true;
    }
    return false;
}

} // namespace

const char* toString(NpcBehaviorClass value) {
    switch (value) {
        case NpcBehaviorClass::Insufficient: return "insufficient_samples";
        case NpcBehaviorClass::Dead: return "dead";
        case NpcBehaviorClass::Moving: return "moving";
        case NpcBehaviorClass::StationaryStateChanging: return "stationary_state_changing";
        case NpcBehaviorClass::StationaryStateUnchanged: return "stationary_state_unchanged";
        case NpcBehaviorClass::Oscillating: return "oscillating";
        case NpcBehaviorClass::StateCycling: return "state_cycling";
    }
    return "unknown";
}

NpcBehaviorReport analyzeNpcBehavior(const std::vector<NpcSample>& samples, const NpcBehaviorConfig& config) {
    NpcBehaviorReport report;
    report.sampleCount = samples.size();
    if (samples.size() < 2) return report;

    std::vector<std::string> collapsed;
    std::string previousState;
    std::string previousRoutine;
    size_t anchor = 0;
    float lastDx = 0.0f, lastDy = 0.0f;
    float maxFromStart = 0.0f;
    bool haveDirection = false;
    for (size_t i = 0; i < samples.size(); ++i) {
        const NpcSample& s = samples[i];
        addUnique(report.distinctStates, s.aiState);
        if (i == 0) {
            previousState = s.aiState;
            previousRoutine = s.routine;
            if (!s.aiState.empty()) collapsed.push_back(s.aiState);
            continue;
        }
        report.pathLength += dist(samples[i - 1], s);
        maxFromStart = std::max(maxFromStart, dist(samples.front(), s));
        if (s.aiState != previousState) {
            ++report.stateChanges;
            if (!s.aiState.empty()) collapsed.push_back(s.aiState);
            previousState = s.aiState;
        }
        if (s.routine != previousRoutine) {
            ++report.routineChanges;
            previousRoutine = s.routine;
        }
        // Stationary window: time since the anchor sample while within threshold of the anchor.
        if (dist(samples[anchor], s) < config.moveThreshold) {
            report.longestStationaryMs = std::max<std::uint64_t>(
                report.longestStationaryMs, s.elapsedMs >= samples[anchor].elapsedMs ?
                    s.elapsedMs - samples[anchor].elapsedMs : 0);
        } else {
            anchor = i;
        }
        // Direction reversal on the horizontal plane for steps that are real movement.
        const float dx = s.x - samples[i - 1].x, dy = s.y - samples[i - 1].y;
        if (std::sqrt(dx * dx + dy * dy) >= config.moveThreshold * 0.5f) {
            if (haveDirection && (dx * lastDx + dy * lastDy) < 0.0f) ++report.directionReversals;
            lastDx = dx;
            lastDy = dy;
            haveDirection = true;
        }
    }
    report.netDisplacement = dist(samples.front(), samples.back());
    const std::uint64_t duration = samples.back().elapsedMs - samples.front().elapsedMs;
    // Jitter accumulates in path length, so stationarity is judged by the farthest point from the start.
    const bool stationaryWhole = maxFromStart < config.moveThreshold;
    const bool cycle = hasStateCycle(collapsed, config.cycleRepeats);

    if (samples.back().dead) {
        report.classification = NpcBehaviorClass::Dead;
        report.findings.push_back({"npc_dead", "last sample reports the NPC as dead",
            "engine read of the dead flag in the last sample"});
        return report;
    }
    if (cycle) {
        report.classification = NpcBehaviorClass::StateCycling;
        report.findings.push_back({"state_cycling",
            "script AI state alternated between the same states at least " + std::to_string(config.cycleRepeats) + " times",
            "heuristic: may be a script loop (for example perception or re-entry loop) or a legitimate cycle"});
    } else if (report.directionReversals >= 3 && report.netDisplacement < report.pathLength * 0.35f) {
        report.classification = NpcBehaviorClass::Oscillating;
        report.findings.push_back({"position_oscillation",
            std::to_string(report.directionReversals) + " horizontal direction reversals, net displacement much smaller than path length",
            "heuristic: may indicate path-finding or blocking trouble, or intended patrol/pacing"});
    } else if (stationaryWhole) {
        report.classification = report.stateChanges > 0 ? NpcBehaviorClass::StationaryStateChanging
                                                         : NpcBehaviorClass::StationaryStateUnchanged;
        if (report.stateChanges == 0 && duration >= config.stationaryMs) {
            report.findings.push_back({"no_movement_state_unchanged",
                "no movement and no AI state change over " + std::to_string(duration) + " ms",
                "heuristic: either an intentional wait (sleep, stand, guard) or a stuck NPC; compare routine/time of day"});
        }
    } else {
        report.classification = NpcBehaviorClass::Moving;
    }
    if (report.classification == NpcBehaviorClass::Moving && report.stateChanges == 0 && duration >= config.stationaryMs) {
        report.findings.push_back({"moving_without_state_change",
            "NPC moved " + std::to_string(static_cast<int>(report.pathLength)) + " units while the AI state stayed unchanged",
            "observation only; typical for walking inside a single script state"});
    }
    if (report.longestStationaryMs >= config.stationaryMs && report.classification != NpcBehaviorClass::StationaryStateUnchanged &&
        !stationaryWhole) {
        report.findings.push_back({"stationary_window",
            "longest stationary window " + std::to_string(report.longestStationaryMs) + " ms",
            "observation of sampled positions only"});
    }
    if (report.routineChanges > 0) {
        report.findings.push_back({"routine_changed",
            "routine name changed " + std::to_string(report.routineChanges) + " time(s) during sampling",
            "engine read of routine name in two samples; the cause is not known"});
    }
    return report;
}

} // namespace devbridge::gameplay
