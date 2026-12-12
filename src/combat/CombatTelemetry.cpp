#include "combat/CombatTelemetry.hpp"

#include <algorithm>

namespace devbridge::combat {

namespace {
bool isAttackAction(Action a) {
    return a == Action::Attack || a == Action::ComboAttack || a == Action::Counterattack;
}
bool isEvasion(Action a) {
    return a == Action::Dodge || a == Action::Retreat || a == Action::StrafeLeft || a == Action::StrafeRight;
}
bool trackedAction(Action a) { return isAttackAction(a) || a == Action::Block || isEvasion(a); }
}  // namespace

bool CombatTelemetry::recordDecision(std::uint64_t nowMs, Action action, const std::string& reason,
                                     const Observation& at) {
    if (!trackedAction(action)) return false;
    if (hasOpen_) return false;  // jedna otwarta decyzja naraz; kolejna po rozstrzygnięciu
    open_ = Open{};
    open_.id = nextId_++;
    open_.action = action;
    open_.reason = reason;
    open_.startedMs = nowMs;
    open_.healthAtStart = at.playerHealth;
    open_.lowestHealth = at.playerHealth;
    open_.hitsAtStart = at.confirmedHits;
    open_.enemyAttackAtStart = isThreatening(at.targetMove);
    open_.enemyAttack = open_.enemyAttackAtStart;
    hasOpen_ = true;
    ++decisions_;
    return true;
}

Outcome CombatTelemetry::resolve(const Open& open, const Observation& now, bool timedOut, bool interrupted) {
    Outcome out;
    out.decisionId = open.id;
    out.action = std::string(toString(open.action));
    out.reason = open.reason;
    out.startedMs = open.startedMs;
    out.resolvedMs = now.nowMs;
    out.inputAnimationObserved = open.action == Action::Block ? open.parade : open.animation;
    out.enemyAttackObserved = open.enemyAttack;
    out.damageTaken = std::max(0, open.healthAtStart - open.lowestHealth);
    out.hitsConfirmed = std::max(0, now.confirmedHits - open.hitsAtStart);
    if (interrupted) {
        out.result = "interrupted";
        out.inference = "combat ended before the outcome window closed";
    } else if (isAttackAction(open.action)) {
        if (out.hitsConfirmed > 0) {
            out.result = "hit_confirmed";
            out.inference = "a damage record for the target was matched; the attack input was accepted";
        } else if (open.animation) {
            out.result = timedOut ? "animation_no_hit" : "animation_observed";
            out.inference = "the engine took the input (attack phase observed) but no hit was confirmed; the attack may have missed or been blocked";
        } else {
            out.result = "no_animation";
            out.inference = "no attack phase was observed after the input; it may have been rejected or too late to see";
        }
    } else if (open.action == Action::Block) {
        if (open.parade && out.damageTaken == 0) {
            out.result = "block_no_damage";
            out.inference = open.enemyAttack ? "parade observed, no HP loss while the enemy attacked; damage reduction cannot be measured"
                                             : "parade observed without an enemy attack; nothing was blocked";
        } else if (open.parade) {
            out.result = "block_damage_taken";
            out.inference = "parade observed but HP dropped; the amount prevented is unknown";
        } else {
            out.result = out.damageTaken > 0 ? "block_not_observed_damage_taken" : "block_not_observed";
            out.inference = "no parade phase was observed after the block input";
        }
    } else {
        if (out.damageTaken > 0) {
            out.result = "hit_despite_evasion";
            out.inference = "HP dropped during the evasion window";
        } else if (open.enemyAttack) {
            out.result = "no_damage_during_threat";
            out.inference = "no HP loss while the enemy attacked; the enemy may simply have missed, so evasion success is not proven";
        } else {
            out.result = "movement_only";
            out.inference = "no enemy attack was observed during the movement";
        }
    }
    return out;
}

void CombatTelemetry::remember(const Outcome& outcome) {
    ++counts_[outcome.action + ":" + outcome.result];
    damageTaken_ += outcome.damageTaken;
    recent_.push_back(outcome);
    if (recent_.size() > 8) recent_.erase(recent_.begin());
}

std::vector<Outcome> CombatTelemetry::observe(const Observation& o) {
    std::vector<Outcome> resolved;
    if (!hasOpen_) return resolved;
    open_.lowestHealth = std::min(open_.lowestHealth, o.playerHealth);
    if (isThreatening(o.targetMove)) open_.enemyAttack = true;
    if (o.playerMove == FightMoveKind::Parade) open_.parade = true;
    if (isAttackAction(open_.action) &&
        (o.playerMove == FightMoveKind::Windup || o.playerMove == FightMoveKind::Strike ||
         o.playerMove == FightMoveKind::ComboWindow || o.playerMove == FightMoveKind::Recovery))
        open_.animation = true;
    const bool hit = isAttackAction(open_.action) && o.confirmedHits > open_.hitsAtStart;
    const bool timedOut = o.nowMs >= open_.startedMs && o.nowMs - open_.startedMs >= windowMs_;
    if (hit || timedOut) {
        const Outcome out = resolve(open_, o, timedOut, false);
        hasOpen_ = false;
        remember(out);
        resolved.push_back(out);
    }
    return resolved;
}

std::vector<Outcome> CombatTelemetry::finish(const Observation& o) {
    std::vector<Outcome> resolved;
    if (!hasOpen_) return resolved;
    open_.lowestHealth = std::min(open_.lowestHealth, o.playerHealth);
    const Outcome out = resolve(open_, o, false, true);
    hasOpen_ = false;
    remember(out);
    resolved.push_back(out);
    return resolved;
}

}  // namespace devbridge::combat
