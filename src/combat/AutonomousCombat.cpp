#include "AutonomousCombat.hpp"

#include <algorithm>
#include <cmath>

namespace devbridge::combat::autonomous {

std::string_view toString(HeroPhase phase) {
    switch (phase) {
        case HeroPhase::Free: return "free";
        case HeroPhase::PreHit: return "pre_hit";
        case HeroPhase::ComboWindow: return "combo_window";
        case HeroPhase::PostHit: return "post_hit";
        case HeroPhase::Parade: return "parade";
        case HeroPhase::JumpBack: return "jump_back";
        case HeroPhase::Staggered: return "staggered";
        case HeroPhase::Drawing: return "drawing";
    }
    return "unknown";
}

std::string_view toString(Maneuver maneuver) {
    switch (maneuver) {
        case Maneuver::Wait: return "wait";
        case Maneuver::Approach: return "approach";
        case Maneuver::Strike: return "strike";
        case Maneuver::Chain: return "chain";
        case Maneuver::Sustain: return "sustain";
        case Maneuver::Release: return "release";
        case Maneuver::Parade: return "parade";
        case Maneuver::JumpBack: return "jump_back";
        case Maneuver::Strafe: return "strafe";
        case Maneuver::Shoot: return "shoot";
        case Maneuver::Cast: return "cast";
    }
    return "unknown";
}

std::string_view toString(Style style) {
    return style == Style::Forward ? "forward" : style == Style::Left ? "left" : "right";
}

int Brain::chooseFoe(const View& view) {
    int current = -1, best = -1;
    float bestScore = 0.0f, currentScore = 0.0f;
    for (std::size_t i = 0; i < view.foes.size(); ++i) {
        const Foe& foe = view.foes[i];
        if (foe.health <= 0) continue;
        // Lower is better: near, in front, close to defeat, and actually fighting the hero.
        const float score = std::min(foe.gap, 4000.0f) + std::abs(foe.bearing) * 0.9f +
            std::min(foe.health, 200) * 0.4f + (foe.targetsHero ? 0.0f : 250.0f) -
            (foe.heroReaches && foe.heroFaces ? 60.0f : 0.0f);
        if (foe.id == focusId_) { current = static_cast<int>(i); currentScore = score; }
        if (best < 0 || score < bestScore) { best = static_cast<int>(i); bestScore = score; }
    }
    if (best < 0) return -1;
    const bool cooled = view.nowMs >= lastSwitchAtMs_ + tuning_.switchCooldownMs;
    // Changing the focus in the middle of a blow would turn the hero away from it.
    if (current >= 0 && (current == best || !cooled || view.phase != HeroPhase::Free ||
        bestScore + 110.0f >= currentScore))
        return current;
    if (focusId_ != 0) ++focusChanges_;
    focusId_ = view.foes[static_cast<std::size_t>(best)].id;
    lastSwitchAtMs_ = view.nowMs;
    return best;
}

int Brain::mostUrgentThreat(const View& view) const {
    int result = -1;
    float impact = std::numeric_limits<float>::infinity();
    for (std::size_t i = 0; i < view.foes.size(); ++i) {
        const Foe& foe = view.foes[i];
        if (foe.health <= 0 || !foe.swinging || !foe.targetsHero || !(foe.impactMs >= 0.0f) ||
            foe.gap > foe.foeRange + tuning_.lungeMargin) continue;
        if (foe.impactMs < impact) { impact = foe.impactMs; result = static_cast<int>(i); }
    }
    return result;
}

bool Brain::canDefend(const View& view, const Foe& foe) const {
    // The engine accepts a parade only from an attacker in the front half.
    const bool parade = options_.allowBlock && view.melee && foe.parryable && std::abs(foe.bearing) <= 85.0f;
    const bool jump = options_.allowDodge && !view.backBlocked && std::abs(foe.bearing) <= 85.0f &&
        (view.melee || foe.impactMs >= tuning_.fistJumpLead);
    return parade || jump;
}

Command Brain::defend(const View& view, int index) {
    const Foe& foe = view.foes[static_cast<std::size_t>(index)];
    Command command;
    command.foe = index;
    const bool parade = options_.allowBlock && view.melee && foe.parryable;
    if (!parade && view.phase != HeroPhase::Free) {
        // During the own blow the engine turns BACK into an ordinary parade, which does not stop a beast.
        pressedAtMs_ = 0;
        command.maneuver = Maneuver::Release;
        command.reason = "freeing_for_the_jump";
        return command;
    }
    command.started = true;
    pressedAtMs_ = view.nowMs;
    if (parade) {
        command.maneuver = Maneuver::Parade;
        command.keys = KeyAction | KeyBack;
        command.reason = "blow_from_armed_foe";
    } else {
        command.maneuver = Maneuver::JumpBack;
        command.keys = KeyBack;
        command.reason = "blow_that_an_ordinary_parade_cannot_stop";
    }
    pressed_ = command.maneuver;
    return command;
}

void Brain::onOwnImpact(std::uint64_t nowMs) {
    if (strikeAtMs_ == 0 || nowMs < strikeAtMs_ || nowMs - strikeAtMs_ > 1500) return;
    float& known = ownImpact_[static_cast<std::size_t>(style_)];
    known += (static_cast<float>(nowMs - strikeAtMs_) - known) * 0.35f;
    strikeAtMs_ = 0;
}

void Brain::onOwnBlow(bool hit) {
    int& misses = style_ == Style::Forward ? forwardMisses_ : sideMisses_;
    misses = hit ? 0 : misses + 1;
    if (style_ == Style::Forward && forwardMisses_ >= 2) sideMisses_ = forwardMisses_ = 0;
}

Style Brain::nextStyle(const View& view, const Foe& foe) const {
    if (!view.melee) return Style::Forward;     // the engine has no side blows for bare hands
    switch (options_.style) {
        case 0: return Style::Forward;
        case 1: return Style::Left;
        case 2: return Style::Right;
        default: break;
    }
    // A side blow is quick but is struck on the spot. A foe that keeps stepping out of it is followed with
    // a forward blow. Its long recovery is too dangerous beside a foe that stands close or attacks.
    if (sideMisses_ >= 2 && !foe.swinging && view.nowMs >= counterUntilMs_ && foe.gap > foe.heroRange * 0.4f)
        return Style::Forward;
    return style_ == Style::Left ? Style::Right : Style::Left;
}

Command Brain::strike(const View& view, int foe, std::string_view reason) {
    Command command;
    command.foe = foe;
    command.maneuver = Maneuver::Strike;
    command.style = style_ = nextStyle(view, view.foes[static_cast<std::size_t>(foe)]);
    command.keys = KeyAction | (style_ == Style::Forward ? KeyForward : style_ == Style::Left ? KeyLeft : KeyRight);
    command.reason = reason;
    command.started = true;
    pressed_ = Maneuver::Strike;
    pressedAtMs_ = view.nowMs;
    strikeAtMs_ = view.nowMs;
    chain_ = 0;
    windowUsed_ = false;
    if (options_.allowCounterattack && view.nowMs < counterUntilMs_) {
        ++counters_;
        counterUntilMs_ = 0;
        command.reason = "counterattack";
    }
    return command;
}

Command Brain::melee(const View& view, int focus) {
    Command command;
    command.foe = focus;
    const Foe& foe = view.foes[static_cast<std::size_t>(focus)];
    const int threatIndex = mostUrgentThreat(view);
    const Foe* threat = threatIndex >= 0 ? &view.foes[static_cast<std::size_t>(threatIndex)] : nullptr;
    const float lead = tuning_.reactLead + (view.phase == HeroPhase::Free ? 0.0f : tuning_.freeingLead);
    const bool threatNow = threat && threat->impactMs <= lead &&
        threat->impactMs >= tuning_.minimumLead && canDefend(view, *threat);

    switch (view.phase) {
        case HeroPhase::Staggered:
        case HeroPhase::Drawing:
        case HeroPhase::Parade:
        case HeroPhase::JumpBack:
            pressedAtMs_ = 0;
            command.reason = toString(view.phase);
            return command;
        case HeroPhase::PreHit:
            // The engine resolves a side blow only while ACTION stays held.
            pressedAtMs_ = 0;
            windowUsed_ = false;
            command.maneuver = Maneuver::Sustain;
            command.style = style_;
            command.keys = style_ == Style::Forward ? KeyNone : KeyAction;
            command.reason = "own_blow";
            return command;
        case HeroPhase::ComboWindow: {
            pressedAtMs_ = 0;
            if (threatNow) return defend(view, threatIndex);
            // The number of forward blows depends on the hero's skill. Side blows follow one another freely.
            const bool allowed = options_.allowCombo && chain_ + 1 < options_.comboMaxSteps &&
                (style_ != Style::Forward || view.comboStep + 1 < view.comboMax);
            const bool safe = !threat || threat->impactMs > ownImpactMs(Style::Forward) + tuning_.tradeMargin;
            if (allowed && foe.heroReaches && foe.heroFaces && !foe.parading && safe) {
                if (windowUsed_) {
                    command.maneuver = Maneuver::Sustain;
                    command.style = style_;
                    command.keys = style_ == Style::Forward ? KeyNone : KeyAction;
                    command.reason = "chain_pressed";
                    return command;
                }
                windowUsed_ = true;
                ++chain_;
                command.maneuver = Maneuver::Chain;
                command.started = true;
                // Side blows continue with the opposite side, forward blows with the engine chain.
                if (style_ != Style::Forward) style_ = style_ == Style::Left ? Style::Right : Style::Left;
                command.style = style_;
                command.keys = KeyAction | (style_ == Style::Forward ? KeyForward : style_ == Style::Left ? KeyLeft : KeyRight);
                command.reason = "combo_window";
                return command;
            }
            command.maneuver = Maneuver::Release;
            command.reason = "end_of_chain";
            return command;
        }
        case HeroPhase::PostHit:
            pressedAtMs_ = 0;
            if (threatNow) return defend(view, threatIndex);
            command.maneuver = Maneuver::Release;
            command.reason = "recovery";
            return command;
        case HeroPhase::Free:
            break;
    }
    if (pressedAtMs_ != 0) {
        // The key was given to the engine and its message starts in one of the next frames.
        if (view.nowMs < pressedAtMs_ + tuning_.pressTimeoutMs) {
            command.maneuver = Maneuver::Sustain;
            command.style = style_;
            command.keys = pressed_ == Maneuver::Strike && style_ != Style::Forward ? KeyAction : KeyNone;
            command.reason = "press_pending";
            return command;
        }
        ++lostPresses_;
        pressedAtMs_ = 0;
    }

    if (threat) {
        // An earlier blow of the hero interrupts most foes, so it is a defence too.
        const bool firstStrike = threatIndex == focus && foe.heroReaches && foe.heroFaces &&
            ownImpactMs(nextStyle(view, foe)) + tuning_.tradeMargin < threat->impactMs;
        if (firstStrike) return strike(view, focus, "faster_than_the_incoming_blow");
        if (threatNow) return defend(view, threatIndex);
        if (threat->impactMs > tuning_.reactLead && canDefend(view, *threat)) {
            command.reason = "timing_the_defence";
            command.foe = threatIndex;
            return command;
        }
        // Too late or impossible to defend: use the time for an own blow.
    }

    // Several foes: step out of the circle before one of them gets behind the hero.
    if (options_.allowRetreat && options_.allowDodge && !view.backBlocked &&
        view.nowMs >= lastRepositionAtMs_ + tuning_.repositionCooldownMs) {
        int near = 0;
        bool flanked = false, behind = false;
        for (const Foe& other : view.foes) {
            if (other.health <= 0 || other.gap > 260.0f) continue;
            ++near;
            flanked = flanked || std::abs(other.bearing) > 60.0f;
            behind = behind || std::abs(other.bearing) > 125.0f;
        }
        if (near >= 2 && flanked && !behind) {
            lastRepositionAtMs_ = view.nowMs;
            command = Command{};
            command.foe = focus;
            command.maneuver = pressed_ = Maneuver::JumpBack;
            command.keys = KeyBack;
            command.reason = "leaving_the_circle";
            command.started = true;
            pressedAtMs_ = view.nowMs;
            return command;
        }
    }
    if (view.nowMs < strafeUntilMs_ && options_.allowStrafe) {
        if (strafeSide_ > 0 && view.rightBlocked) strafeSide_ = -1;
        else if (strafeSide_ < 0 && view.leftBlocked) strafeSide_ = 1;
        command.maneuver = Maneuver::Strafe;
        command.keys = strafeSide_ > 0 ? KeyStrafeRight : KeyStrafeLeft;
        command.reason = "no_progress";
        return command;
    }
    if (!foe.heroReaches) {
        command.maneuver = Maneuver::Approach;
        // Turn first when the foe is far off the heading; running then would lead away from it.
        command.keys = std::abs(foe.bearing) <= 60.0f ? KeyForward : KeyNone;
        command.reason = "out_of_reach";
        return command;
    }
    if (!foe.heroFaces) {
        command.reason = "turning";
        return command;
    }
    if (!foe.swinging && foe.gap > foe.heroRange - tuning_.commitMargin) {
        command.maneuver = Maneuver::Approach;
        command.keys = KeyForward;
        command.reason = "closing_in";
        return command;
    }
    return strike(view, focus, "in_reach");
}

Command Brain::ranged(const View& view, int focus) {
    Command command;
    command.foe = focus;
    const Foe& foe = view.foes[static_cast<std::size_t>(focus)];
    if (view.phase == HeroPhase::Staggered || view.phase == HeroPhase::Drawing) {
        aimStartedAtMs_ = 0;
        command.reason = toString(view.phase);
        return command;
    }
    if (!view.lineOfSight || foe.gap > 2600.0f) {
        aimStartedAtMs_ = 0;
        command.maneuver = Maneuver::Approach;
        command.keys = KeyForward;
        command.reason = view.lineOfSight ? "too_far_for_a_shot" : "no_line_of_sight";
        return command;
    }
    command.maneuver = Maneuver::Shoot;
    command.keys = KeyAction;
    command.reason = "aiming";
    if (!view.aiming) { aimStartedAtMs_ = 0; return command; }
    if (!aimStartedAtMs_) aimStartedAtMs_ = view.nowMs;
    // The engine turns the aim toward the target during the aiming animation.
    if (view.nowMs >= aimStartedAtMs_ + 350 && view.nowMs >= lastShotAtMs_ + tuning_.shotIntervalMs && foe.heroFaces) {
        command.keys |= KeyForward;
        command.reason = "shot";
        command.started = true;
        lastShotAtMs_ = view.nowMs;
        aimStartedAtMs_ = 0;
    }
    return command;
}

Command Brain::magic(const View& view, int focus) {
    Command command;
    command.foe = focus;
    const Foe& foe = view.foes[static_cast<std::size_t>(focus)];
    if (view.phase == HeroPhase::Staggered || view.phase == HeroPhase::Drawing) {
        lastShotAtMs_ = view.nowMs;
        command.reason = toString(view.phase);
        return command;
    }
    if (!view.lineOfSight || foe.gap > 1900.0f) {
        command.maneuver = Maneuver::Approach;
        command.keys = KeyForward;
        command.reason = view.lineOfSight ? "too_far_for_a_spell" : "no_line_of_sight";
        return command;
    }
    if (!foe.heroFaces) { command.reason = "turning"; return command; }
    // Hold ACTION with FORWARD until the spell leaves, then release both; the engine needs the release.
    const std::uint64_t cycle = tuning_.shotIntervalMs + 700;
    if (view.nowMs >= lastShotAtMs_ + cycle) { lastShotAtMs_ = view.nowMs; command.started = true; }
    if (view.nowMs - lastShotAtMs_ < cycle - 200) {
        command.maneuver = Maneuver::Cast;
        command.keys = KeyAction | KeyForward;
        command.reason = "casting";
    } else {
        command.maneuver = Maneuver::Release;
        command.reason = "spell_release";
    }
    return command;
}

Command Brain::step(const View& view) {
    const int focus = chooseFoe(view);
    if (focus < 0) return {};
    if (view.mode == Mode::Ranged) return ranged(view, focus);
    if (view.mode == Mode::Magic) return magic(view, focus);
    return melee(view, focus);
}

}  // namespace devbridge::combat::autonomous
