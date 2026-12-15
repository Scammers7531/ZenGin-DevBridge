// Implementacja przenośnej warstwy taktycznej walki. Patrz CombatTactics.hpp.

#include "CombatTactics.hpp"

#include <algorithm>
#include <cmath>

namespace devbridge::combat {

AttackPhase attackPhaseOf(FightMoveKind kind) {
    switch (kind) {
        case FightMoveKind::Windup: return AttackPhase::Windup;
        case FightMoveKind::Strike: return AttackPhase::Strike;
        case FightMoveKind::ComboWindow:
        case FightMoveKind::Recovery: return AttackPhase::Recovery;
        default: return AttackPhase::None;
    }
}

bool isThreatening(FightMoveKind kind) {
    return kind == FightMoveKind::Windup || kind == FightMoveKind::Strike;
}

bool isBusyMove(FightMoveKind kind) {
    switch (kind) {
        case FightMoveKind::Windup:
        case FightMoveKind::Strike:
        case FightMoveKind::ComboWindow:
        case FightMoveKind::Recovery:
        case FightMoveKind::Parade:
        case FightMoveKind::Stumble:
        case FightMoveKind::Downed:
            return true;
        default:
            return false;
    }
}

// Human traces and the retained Wolf telemetry show short recovery windows can
// occur slightly beyond the player's native fight range. This only widens the
// attack-input envelope; ZenGin still resolves movement, animation and damage.
constexpr float kCounterRecoveryRangeMargin = 200.0f;

std::string_view toString(FightMoveKind kind) {
    switch (kind) {
        case FightMoveKind::Unknown: return "unknown";
        case FightMoveKind::Idle: return "idle";
        case FightMoveKind::Locomotion: return "locomotion";
        case FightMoveKind::Windup: return "windup";
        case FightMoveKind::Strike: return "strike";
        case FightMoveKind::ComboWindow: return "combo_window";
        case FightMoveKind::Recovery: return "recovery";
        case FightMoveKind::Parade: return "parade";
        case FightMoveKind::Stumble: return "stumble";
        case FightMoveKind::Downed: return "downed";
        case FightMoveKind::Wait: return "wait";
    }
    return "unknown";
}

DistanceBand classifyDistance(float distance, int fightRange, float closeFraction, float approachMargin) {
    const float range = static_cast<float>(std::max(fightRange, 1));
    if (!std::isfinite(distance)) return DistanceBand::Approach;
    if (distance > range + approachMargin) return DistanceBand::Approach;
    if (distance < range * closeFraction) return DistanceBand::TooClose;
    return DistanceBand::InRange;
}

TacticalProfile profileFor(WeaponClass weapon, EnemyClass enemy) {
    TacticalProfile profile;
    switch (weapon) {
        case WeaponClass::OneHanded:
            profile.attackDelayMs = 750;
            profile.attackRangeMargin = 110;
            profile.maxComboSteps = 2;
            break;
        case WeaponClass::TwoHanded: profile.attackDelayMs = 1000; profile.maxComboSteps = 1; break;
        case WeaponClass::Fist: profile.attackDelayMs = 600; profile.maxComboSteps = 2; break;
        case WeaponClass::Ranged: profile.attackDelayMs = 900; profile.maxComboSteps = 1; profile.strafeUseful = false; break;
        case WeaponClass::None: profile.attackDelayMs = 750; profile.maxComboSteps = 1; break;
    }
    // CanParade is a live animation/window query, not a persistent classification of
    // the opponent's attack. A monster's EV_DEFEND overlay failed to prevent damage
    // in the retained Wolf trace and left the hero in a PARADE move. Prefer movement
    // against beasts; keep the overlay available for humanoid opponents.
    profile.preferDodge = enemy == EnemyClass::Beast;
    return profile;
}

std::string_view toString(Action action) {
    switch (action) {
        case Action::Wait: return "wait";
        case Action::Approach: return "approach";
        case Action::Attack: return "attack";
        case Action::ComboAttack: return "combo_attack";
        case Action::Counterattack: return "counterattack";
        case Action::Block: return "block";
        case Action::Dodge: return "dodge";
        case Action::Retreat: return "retreat";
        case Action::StrafeLeft: return "strafe_left";
        case Action::StrafeRight: return "strafe_right";
    }
    return "wait";
}

Decision decide(const TacticalInput& in) {
    const TacticalOptions& opts = in.options;
    const TacticalProfile& profile = in.profile;
    if (!in.weaponReady) return {Action::Wait, "weapon_not_ready"};
    if (in.guardActive && !isThreatening(in.targetMove))
        return {Action::Wait, "guard_already_active"};

    const Action strafe = in.strafeSide < 0 ? Action::StrafeLeft : Action::StrafeRight;

    const float minimumThreatRange = static_cast<float>(std::max(in.fightRange, 0) + 50);
    const float defensiveRange = std::max(minimumThreatRange,
        std::isfinite(in.threatRange) ? std::max(in.threatRange, 0.0f) : 0.0f);
    if (isThreatening(in.targetMove) && std::isfinite(in.distance) && in.distance <= defensiveRange) {
        if (in.guardActive) return {Action::Wait, "guard_already_active"};
        if (opts.allowRetreat && profile.lowHealthThreshold > 0 && in.playerHealth <= profile.lowHealthThreshold &&
            !in.guardActive)
            return {Action::Retreat, "low_health_under_threat"};
        // targetCanBeParried is the live CanParade query, not an attack-type
        // classification. A false result can simply mean the engine's parade
        // window is not open yet; only the opponent profile selects a dodge.
        if (opts.allowDodge && profile.preferDodge && !in.guardActive)
            return {Action::Dodge, "target_attack_prefer_dodge"};
        if (opts.allowBlock) {
            return {Action::Block, "incoming_attack"};
        }
        return {Action::Wait, "block_disabled_waiting"};
    }

    if (isBusyMove(in.playerMove)) {
        const int limit = std::min(profile.maxComboSteps, std::max(opts.comboMaxSteps, 1));
        const float attackRange = static_cast<float>(std::max(in.fightRange, 0));
        if (in.playerMove == FightMoveKind::ComboWindow && opts.allowCombo && in.comboStep < limit &&
            std::isfinite(in.distance) && in.distance <= attackRange)
            return {Action::ComboAttack, "combo_window_open"};
        return {Action::Wait, "waiting_for_player_recovery"};
    }

    const bool targetVulnerable = in.targetMove == FightMoveKind::Recovery ||
        in.targetMove == FightMoveKind::Stumble || in.targetMove == FightMoveKind::Parade ||
        in.targetMove == FightMoveKind::Downed;
    // Human-controlled traces contain successful normal attacks at up to ~217 units
    // with a 110-unit engine fight range. During a verified opponent recovery, let the
    // engine's own attack animation decide whether that extended approach connects.
    if (targetVulnerable && !in.guardActive && opts.allowCounterattack && std::isfinite(in.distance) &&
        in.distance <= static_cast<float>(std::max(in.fightRange, 0)) + kCounterRecoveryRangeMargin)
        return {Action::Counterattack, "target_recovery_window"};

    // Human traces recorded confirmed one-handed dagger hits at 217 units with an
    // engine fight range of 110. Submit an ordinary game attack inside that observed
    // reach and let ZenGin decide the hit; do not synthesize damage or extend physics.
    const int nativeFightRange = std::max(in.fightRange, 0);
    const int attackRange = nativeFightRange + std::max(profile.attackRangeMargin, 0);
    if (!std::isfinite(in.distance) || in.distance > static_cast<float>(attackRange))
        return {Action::Approach, "target_out_of_attack_range"};

    // The extended range is only an attack-start envelope: the engine still decides
    // whether the attack connects. Do not apply a "too close" threshold derived from
    // that extended envelope. Runtime against a Goblin showed that this could keep the
    // controller strafing at 87-97 units with a native 110-unit fight range, submitting
    // zero attacks until deadlock retreat moved it outside melee range.
    if (in.distance <= static_cast<float>(nativeFightRange))
        return {Action::Attack, "target_in_range"};

    if (in.deadlockLevel >= 2 && opts.allowRetreat) return {Action::Retreat, "deadlock_break_retreat"};
    if (in.deadlockLevel == 1 && opts.allowStrafe && profile.strafeUseful)
        return {strafe, "deadlock_break_strafe"};

    return {Action::Attack, "target_in_range"};
}

float targetScore(const TargetCandidate& candidate) {
    float score = std::isfinite(candidate.distance) ? candidate.distance : 1.0e9f;
    if (candidate.targetsPlayer) {
        score -= 50.0f;
        if (isThreatening(candidate.move)) score -= 150.0f;
    } else if (candidate.hostileToPlayer) score -= 20.0f;
    score += static_cast<float>(std::min(std::max(candidate.health, 0), 500)) * 0.1f;
    return score;
}

TargetSelection selectTarget(const std::vector<TargetCandidate>& candidates, int currentIndex,
                             std::uint64_t nowMs, std::uint64_t lastSwitchAtMs,
                             const TargetSelectionOptions& options) {
    TargetSelection result;
    int best = -1;
    float bestScore = 0.0f;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (!candidates[i].alive) continue;
        const float score = targetScore(candidates[i]);
        if (best < 0 || score < bestScore) {
            best = static_cast<int>(i);
            bestScore = score;
        }
    }
    if (best < 0) {
        result.index = -1;
        result.switched = currentIndex >= 0;
        result.reason = "no_alive_targets";
        return result;
    }
    const bool currentValid = currentIndex >= 0 && static_cast<std::size_t>(currentIndex) < candidates.size() &&
        candidates[static_cast<std::size_t>(currentIndex)].alive;
    if (!currentValid) {
        result.index = best;
        result.switched = best != currentIndex;
        result.reason = "current_unavailable";
        return result;
    }
    result.index = currentIndex;
    if (best == currentIndex) {
        result.reason = "current_best";
        return result;
    }
    if (nowMs >= lastSwitchAtMs && nowMs - lastSwitchAtMs < options.minMsBetweenSwitches) {
        result.reason = "switch_cooldown";
        return result;
    }
    if (bestScore + options.switchMargin < targetScore(candidates[static_cast<std::size_t>(currentIndex)])) {
        result.index = best;
        result.switched = true;
        result.reason = "better_target";
        return result;
    }
    result.reason = "current_retained";
    return result;
}

bool shouldKeepAdaptiveGuard(bool blockAttemptPending, bool focusNeedsImmediateRetarget) {
    return blockAttemptPending && !focusNeedsImmediateRetarget;
}

bool shouldPromoteAdaptiveDefendToParade(bool adaptive, bool blockAttemptPending,
    bool liveCanParade, bool queuedDefendOverlay, bool paradeAlreadyLatched) {
    return adaptive && blockAttemptPending && liveCanParade && queuedDefendOverlay &&
        !paradeAlreadyLatched;
}

bool shouldDodgeOutsideGuardRange(bool adaptive, bool incomingAttack,
    bool liveCanParade, bool inGuardRange, bool dodgeAllowed) {
    return adaptive && incomingAttack && !liveCanParade && !inGuardRange && dodgeAllowed;
}

bool isPlayerParadeEffectAttributableToDefense(bool playerDefendingBefore,
    bool playerParadeMoveBefore, bool playerDefendingAfter, bool playerParadeMoveAfter,
    bool targetParadeMove) {
    const bool playerDefenseObserved = playerDefendingBefore || playerParadeMoveBefore ||
        playerDefendingAfter || playerParadeMoveAfter;
    return playerDefenseObserved && !targetParadeMove;
}

bool isAdaptiveThreatToPlayer(bool hostileToPlayer, bool enemyTargetsPlayer) {
    return hostileToPlayer || enemyTargetsPlayer;
}

void DeadlockDetector::reset(std::uint64_t nowMs, int hits, int playerHealth, int targetHealth, float distance) {
    windowStartMs_ = nowMs;
    hits_ = hits;
    playerHealth_ = playerHealth;
    targetHealth_ = targetHealth;
    distance_ = distance;
    level_ = 0;
    initialized_ = true;
}

int DeadlockDetector::observe(std::uint64_t nowMs, int hits, int playerHealth, int targetHealth, float distance) {
    if (!initialized_) {
        reset(nowMs, hits, playerHealth, targetHealth, distance);
        return level_;
    }
    // Only getting meaningfully closer is movement progress. Sideways movement or getting
    // farther away must not keep resetting the deadlock timer forever when the hero is
    // circling an obstacle or losing ground to a target.
    const bool distanceImproved = std::isfinite(distance) && std::isfinite(distance_) &&
        distance_ - distance >= 40.0f;
    if (hits != hits_ || playerHealth != playerHealth_ || targetHealth != targetHealth_ || distanceImproved) {
        reset(nowMs, hits, playerHealth, targetHealth, distance);
        return level_;
    }
    if (nowMs >= windowStartMs_ && nowMs - windowStartMs_ >= windowMs_) {
        level_ = std::min(level_ + 1, 2);
        windowStartMs_ = nowMs;
    }
    return level_;
}

}  // namespace devbridge::combat
