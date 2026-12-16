// Implementacja przenośnej logiki kontrolera walki. Patrz CombatControllerCore.hpp.

#include "CombatControllerCore.hpp"

namespace devbridge::combat {

TerminalReason evaluateTerminal(const TerminalInputs& in) {
    if (in.targetDead) return TerminalReason::TargetDead;
    if (in.stopCondition == "target_neutralized" && in.targetUnconscious) return TerminalReason::TargetUnconscious;
    if ((in.stopCondition == "first_hit" && in.targetHits >= 1) ||
        (in.stopCondition == "hit_count" && in.targetHits >= in.requiredHits)) {
        return in.stopCondition == "first_hit" ? TerminalReason::FirstHit : TerminalReason::HitCountReached;
    }
    if (in.playerHealth <= in.minimumPlayerHealth) return TerminalReason::MinimumPlayerHealthReached;
    if (in.nowMs >= in.deadlineMs) return TerminalReason::TimedOut;
    if (isNoProgress(in.nowMs, in.lastProgressAtMs, in.noProgressLimitMs)) return TerminalReason::NoProgress;
    return TerminalReason::None;
}

std::string_view toReasonString(TerminalReason reason) {
    switch (reason) {
        case TerminalReason::None: return "";
        case TerminalReason::TargetDead: return "target_dead";
        case TerminalReason::TargetUnconscious: return "target_unconscious";
        case TerminalReason::FirstHit: return "first_hit";
        case TerminalReason::HitCountReached: return "hit_count_reached";
        case TerminalReason::MinimumPlayerHealthReached: return "minimum_player_health_reached";
        case TerminalReason::TimedOut: return "timed_out";
        case TerminalReason::NoProgress: return "no_progress";
    }
    return "";
}

bool isSuccessfulTerminal(TerminalReason reason) {
    switch (reason) {
        case TerminalReason::TargetDead:
        case TerminalReason::TargetUnconscious:
        case TerminalReason::FirstHit:
        case TerminalReason::HitCountReached:
            return true;
        default:
            return false;
    }
}

bool isNoProgress(std::uint64_t nowMs, std::uint64_t lastProgressAtMs, std::int64_t limitMs) {
    if (nowMs < lastProgressAtMs) return false;  // zegar cofnięty: nie oceniamy braku postępu
    const std::uint64_t elapsed = nowMs - lastProgressAtMs;
    return limitMs >= 0 && elapsed >= static_cast<std::uint64_t>(limitMs);
}

bool registerDistanceProgress(float& lastDistance, float distance, float thresholdUnits) {
    if (!std::isfinite(distance)) return false;
    if (lastDistance - distance >= thresholdUnits) {
        lastDistance = distance;
        return true;
    }
    return false;
}

bool isTargetHealthProgress(int previousTargetHealth, int currentTargetHealth) {
    return currentTargetHealth < previousTargetHealth;
}

HitScan scanPlayerHits(const DamageRecord* records, std::size_t count,
                       std::uint64_t lastSeenEventId, std::uint64_t nextEventId,
                       const std::string& targetVobId, const std::string& playerVobId) {
    HitScan result;
    for (std::size_t i = 0; i < count; ++i) {
        const DamageRecord& r = records[i];
        if (r.eventId <= lastSeenEventId) continue;
        if (r.victimVobId == targetVobId && r.attackerVobId && *r.attackerVobId == playerVobId &&
            r.actualHpLoss > 0) {
            ++result.newHits;
        }
    }
    result.lastEventId = nextEventId > 0 ? nextEventId - 1 : 0;
    return result;
}

}  // namespace devbridge::combat
