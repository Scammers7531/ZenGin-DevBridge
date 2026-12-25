// ZenGin DevBridge: portable core of the autonomous combat controller (v0.9.5).
//
// The core has no engine types. Once per player AI frame the adapter passes a View (engine facts)
// and receives a Command (logical keys for this one frame). The engine alone resolves hits,
// parries and damage; the core never changes them.
//
// Architecture: a frame-level state machine that follows the phases of the engine animation,
// a scored choice at the few points where the hero is free to act, and defence as an interrupt
// with priority over both.

#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <string_view>
#include <vector>

namespace devbridge::combat::autonomous {

enum Key : unsigned {
    KeyNone = 0, KeyAction = 1, KeyForward = 2, KeyBack = 4, KeyLeft = 8, KeyRight = 16,
    KeyStrafeLeft = 32, KeyStrafeRight = 64,
};

// Phase of the hero, read from the engine animation controller.
enum class HeroPhase { Free, PreHit, ComboWindow, PostHit, Parade, JumpBack, Staggered, Drawing };
enum class Style { Forward, Left, Right };
enum class Mode { Melee, Ranged, Magic };
enum class Maneuver { Wait, Approach, Strike, Chain, Sustain, Release, Parade, JumpBack, Strafe, Shoot, Cast };

std::string_view toString(HeroPhase phase);
std::string_view toString(Maneuver maneuver);
std::string_view toString(Style style);

struct Foe {
    int id = 0;                 // stable within one fight
    int health = 0;
    float gap = std::numeric_limits<float>::infinity(); // surface distance, engine units (cm)
    float bearing = 0.0f;       // degrees from the hero's heading, signed, right is positive
    bool heroReaches = false;   // the engine's own range test for the hero's weapon
    bool heroFaces = false;     // the engine's own focus test
    float heroRange = std::numeric_limits<float>::infinity(); // surface distance at which the hero's blow connects
    float foeRange = 0.0f;      // surface distance at which the foe's blow connects
    bool swinging = false;      // a blow is under way and has not been resolved
    float impactMs = std::numeric_limits<float>::infinity(); // time until the engine resolves that blow
    bool parryable = false;     // an ordinary parade stops this foe
    bool parading = false;
    bool targetsHero = false;
};

struct View {
    std::uint64_t nowMs = 0;
    Mode mode = Mode::Melee;
    HeroPhase phase = HeroPhase::Free;
    int comboStep = 0;          // engine combo number of the current blow, zero based
    int comboMax = 1;           // number of blows the engine allows in one chain
    bool melee = true;          // a blade is drawn (false for fists)
    int health = 0;
    int healthMax = 1;
    bool backBlocked = false;
    bool leftBlocked = false;
    bool rightBlocked = false;
    bool lineOfSight = true;
    bool aiming = false;        // ranged weapon: the aiming animation is active
    std::vector<Foe> foes;
};

struct Options {
    bool allowBlock = true;
    bool allowDodge = true;
    bool allowStrafe = true;
    bool allowCombo = true;
    bool allowCounterattack = true;
    bool allowRetreat = true;
    int comboMaxSteps = 4;
    int style = 3;              // 0 forward, 1 left, 2 right, 3 automatic
};

// Times in milliseconds, distances in engine units.
struct Tuning {
    float reactLead = 330.0f;      // a defence starts when an impact is this close
    float minimumLead = 40.0f;     // below this a new animation cannot start in time
    float tradeMargin = 90.0f;     // own blow must resolve this much earlier than the foe's
    float lungeMargin = 90.0f;     // a foe moves forward while it swings
    float commitMargin = 30.0f;    // a blow from the very edge misses a foe that shifts its weight back
    float fistJumpLead = 230.0f;   // bare hands cannot parry a beast; the jump must win distance in time
    float freeingLead = 130.0f;    // time to leave the own animation before a jump back
    std::uint64_t pressTimeoutMs = 260;     // no engine reaction to a press: the press is lost
    std::uint64_t switchCooldownMs = 700;
    std::uint64_t repositionCooldownMs = 1800;
    std::uint64_t strafeMs = 420;
    std::uint64_t shotIntervalMs = 900;
};

struct Command {
    unsigned keys = KeyNone;
    Maneuver maneuver = Maneuver::Wait;
    Style style = Style::Forward;
    std::string_view reason = "idle";
    int foe = -1;               // index in View::foes
    bool started = false;       // a new maneuver started in this frame
};

// A counterattack counts when it takes health from the foe whose blow the hero has just defended.
constexpr std::uint64_t kCounterHitWindowMs = 1500;
constexpr bool isCounterHit(int healthLoss, std::uint64_t defendedAtMs, std::uint64_t nowMs) {
    return healthLoss > 0 && defendedAtMs != 0 && nowMs >= defendedAtMs && nowMs - defendedAtMs <= kCounterHitWindowMs;
}

class Brain {
public:
    explicit Brain(Options options = {}, Tuning tuning = {}) : options_(options), tuning_(tuning) {}

    Command step(const View& view);

    // Reports from the engine hooks.
    void onOwnImpact(std::uint64_t nowMs);
    // The engine resolved the hero's own blow and it was not parried.
    void onOwnBlow(bool hit);
    void onDefended(std::uint64_t nowMs) { counterUntilMs_ = nowMs + 900; }

    int focusId() const { return focusId_; }
    // Time from the key press to the resolution of the hero's own blow, learned per style.
    float ownImpactMs(Style style) const { return ownImpact_[static_cast<std::size_t>(style)]; }
    int lostPresses() const { return lostPresses_; }
    int focusChanges() const { return focusChanges_; }
    int counters() const { return counters_; }
    // The hero presses a way without moving: step aside for a moment.
    void nudge(std::uint64_t nowMs) { strafeUntilMs_ = nowMs + tuning_.strafeMs; strafeSide_ = -strafeSide_; }

private:
    int chooseFoe(const View& view);
    int mostUrgentThreat(const View& view) const;
    bool canDefend(const View& view, const Foe& foe) const;
    Command defend(const View& view, int foe);
    Command strike(const View& view, int foe, std::string_view reason);
    Command melee(const View& view, int foe);
    Command ranged(const View& view, int foe);
    Command magic(const View& view, int foe);
    Style nextStyle(const View& view, const Foe& foe) const;

    Options options_;
    Tuning tuning_;
    int focusId_ = 0;
    std::uint64_t lastSwitchAtMs_ = 0;
    std::uint64_t pressedAtMs_ = 0;       // a melee press waits for the engine reaction
    Maneuver pressed_ = Maneuver::Wait;
    Style style_ = Style::Left;
    std::uint64_t strikeAtMs_ = 0;
    int sideMisses_ = 0, forwardMisses_ = 0;
    int chain_ = 0;                       // blows pressed in the current chain after the first
    bool windowUsed_ = false;             // a direction was pressed in this combo window
    std::uint64_t counterUntilMs_ = 0;
    std::uint64_t lastRepositionAtMs_ = 0;
    std::uint64_t strafeUntilMs_ = 0;
    std::uint64_t aimStartedAtMs_ = 0;
    std::uint64_t lastShotAtMs_ = 0;
    int strafeSide_ = 1;
    int lostPresses_ = 0;
    int focusChanges_ = 0;
    int counters_ = 0;
    std::array<float, 3> ownImpact_{{380.0f, 330.0f, 330.0f}};
};

}  // namespace devbridge::combat::autonomous
