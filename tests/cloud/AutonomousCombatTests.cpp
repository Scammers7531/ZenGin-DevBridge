// Testy jednostkowe przenośnego rdzenia autonomicznej walki (src/combat/AutonomousCombat.*).
// Unit tests of the portable autonomous combat core. No Gothic and no Union API are needed.

#include "combat/AutonomousCombat.hpp"

#include <cstdio>

using namespace devbridge::combat::autonomous;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool condition, const char* name) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::fprintf(stderr, "FAIL: %s\n", name);
    }
}

Foe foeInReach(int id = 1) {
    Foe foe;
    foe.id = id;
    foe.health = 60;
    foe.gap = 80.0f;
    foe.heroReaches = true;
    foe.heroFaces = true;
    foe.foeRange = 120.0f;
    foe.targetsHero = true;
    return foe;
}

View viewWith(std::vector<Foe> foes, std::uint64_t now = 10000) {
    View view;
    view.nowMs = now;
    view.health = view.healthMax = 200;
    view.foes = std::move(foes);
    return view;
}

void swing(Foe& foe, float impactMs) {
    foe.swinging = true;
    foe.impactMs = impactMs;
}

void testNoFoe() {
    Brain brain;
    check(brain.step(viewWith({})).keys == KeyNone, "no foe: no keys");
    Foe dead = foeInReach();
    dead.health = 0;
    check(brain.step(viewWith({dead})).foe == -1, "a beaten foe is not chosen");
}

void testApproachAndTurn() {
    Brain brain;
    Foe foe = foeInReach();
    foe.heroReaches = false;
    foe.gap = 900.0f;
    Command command = brain.step(viewWith({foe}));
    check(command.maneuver == Maneuver::Approach && command.keys == KeyForward, "runs to a foe out of reach");
    foe.bearing = 140.0f;
    check(Brain().step(viewWith({foe})).keys == KeyNone, "turns before running when the foe is behind");
    foe = foeInReach();
    foe.heroFaces = false;
    check(Brain().step(viewWith({foe})).keys == KeyNone, "does not strike a foe outside the engine focus");
}

// A side blow counts only while ACTION stays held until the engine has resolved it.
void testSideBlowKeepsAction() {
    Brain brain;
    View view = viewWith({foeInReach()});
    Command command = brain.step(view);
    check(command.maneuver == Maneuver::Strike && command.started, "strikes in reach");
    check((command.keys & KeyAction) && (command.keys & (KeyLeft | KeyRight)), "automatic style uses side blows");
    view.nowMs += 16;
    command = brain.step(view);
    check(command.keys == KeyAction, "holds ACTION while the press is pending");
    view.nowMs += 60;
    view.phase = HeroPhase::PreHit;
    command = brain.step(view);
    check(command.maneuver == Maneuver::Sustain && command.keys == KeyAction, "holds ACTION before the hit frame");
    view.nowMs += 200;
    view.phase = HeroPhase::ComboWindow;
    command = brain.step(view);
    check(command.maneuver == Maneuver::Chain, "an untrained hero can follow with the opposite side");
}

void testForwardChainNeedsSkill() {
    Options options;
    options.style = 0;
    Brain brain(options);
    View view = viewWith({foeInReach()});
    check(brain.step(view).keys == (KeyAction | KeyForward), "forward style");
    view.phase = HeroPhase::PreHit;
    check(brain.step(view).keys == KeyNone, "a forward blow needs no held key");
    view.phase = HeroPhase::ComboWindow;
    check(brain.step(view).maneuver == Maneuver::Release, "the engine limits forward blows by skill");
    view.comboMax = 2;
    check(brain.step(view).maneuver == Maneuver::Chain, "a trained hero chains forward blows");
}

void testCommitDistance() {
    Foe edge = foeInReach();
    edge.heroRange = 110.0f;
    edge.gap = 105.0f;
    check(Brain().step(viewWith({edge})).reason == "closing_in", "closes in instead of striking from the edge");
    swing(edge, 900.0f);
    check(Brain().step(viewWith({edge})).maneuver == Maneuver::Strike, "a foe that comes closer is struck at once");
}

void testStyleFollowsResults() {
    Brain brain;
    Foe foe = foeInReach();
    foe.heroRange = 140.0f;
    View view = viewWith({foe});
    for (int i = 0; i < 2; ++i) {
        check(brain.step(view).style != Style::Forward, "side blows are the first choice");
        brain.onOwnBlow(false);
        view.nowMs += 1000;
    }
    Brain close = brain;
    check(brain.step(view).style == Style::Forward, "follows a foe that steps out of side blows");
    view.foes[0].gap = 10.0f;
    check(close.step(view).style != Style::Forward, "no slow forward blow beside a close foe");
    view.foes[0].gap = 80.0f;
    brain.onOwnBlow(false);
    view.nowMs += 1000;
    brain.step(view);
    brain.onOwnBlow(false);
    view.nowMs += 1000;
    check(brain.step(view).style != Style::Forward, "returns to side blows when forward blows miss too");
}

void testLostPress() {
    Brain brain;
    View view = viewWith({foeInReach()});
    brain.step(view);
    view.nowMs += 400;
    check(brain.step(view).maneuver == Maneuver::Strike, "a press without engine reaction is repeated");
    check(brain.lostPresses() == 1, "a lost press is counted");
}

void testChain() {
    Brain brain;
    View view = viewWith({foeInReach()});
    view.comboMax = 4;
    const Style first = brain.step(view).style;
    view.nowMs += 200;
    view.phase = HeroPhase::ComboWindow;
    Command command = brain.step(view);
    check(command.maneuver == Maneuver::Chain && command.style != first, "chains with the opposite side");
    const unsigned direction = command.keys & (KeyLeft | KeyRight);
    check(direction != 0, "a chain press has a direction");
    view.nowMs += 16;
    command = brain.step(view);
    check(command.keys == KeyAction, "presses a direction only once in one combo window");
    Options options;
    options.allowCombo = false;
    Brain single(options);
    view = viewWith({foeInReach()});
    view.comboMax = 4;
    single.step(view);
    view.phase = HeroPhase::ComboWindow;
    check(single.step(view).maneuver == Maneuver::Release, "allow_combo=false stops the chain");
}

void testDefence() {
    Foe wolf = foeInReach();
    swing(wolf, 300.0f);
    // Own blow of 330 ms would be later than the bite.
    Command command = Brain().step(viewWith({wolf}));
    check(command.maneuver == Maneuver::JumpBack && command.keys == KeyBack, "jumps back from a beast");
    Foe bandit = wolf;
    bandit.parryable = true;
    command = Brain().step(viewWith({bandit}));
    check(command.maneuver == Maneuver::Parade && command.keys == (KeyAction | KeyBack), "parades an armed foe");
    View fists = viewWith({bandit});
    fists.melee = false;
    check(Brain().step(fists).maneuver == Maneuver::JumpBack, "bare hands cannot parade a weapon");
    fists.foes[0].impactMs = 150.0f;
    const Command punch = Brain().step(fists);
    check(punch.maneuver == Maneuver::Strike && punch.style == Style::Forward, "bare hands strike forward when a jump is too late");
    Foe far = wolf;
    far.gap = 500.0f;
    far.heroReaches = false;
    check(Brain().step(viewWith({far})).maneuver == Maneuver::Approach, "ignores a blow that cannot reach");
    Foe early = wolf;
    swing(early, 400.0f);
    command = Brain().step(viewWith({early}));
    check(command.maneuver == Maneuver::Wait && command.keys == KeyNone, "waits for the right moment of the defence");
    Foe slow = wolf;
    swing(slow, 900.0f);
    check(Brain().step(viewWith({slow})).maneuver == Maneuver::Strike, "strikes first when the own blow is faster");
    Foe other = foeInReach(2);
    other.targetsHero = false;
    swing(other, 200.0f);
    check(Brain().step(viewWith({other})).maneuver == Maneuver::Strike, "does not defend against a blow aimed at others");
}

void testDefenceOptions() {
    Options options;
    options.allowBlock = false;
    options.allowDodge = false;
    Foe foe = foeInReach();
    foe.parryable = true;
    swing(foe, 200.0f);
    const Maneuver maneuver = Brain(options).step(viewWith({foe})).maneuver;
    check(maneuver != Maneuver::Parade && maneuver != Maneuver::JumpBack, "disabled defence stays disabled");
    foe.parryable = false;
    View walled = viewWith({foe});
    walled.backBlocked = true;
    check(Brain().step(walled).maneuver != Maneuver::JumpBack, "does not jump into a wall");
}

void testNeverInterruptsOwnBlow() {
    Foe foe = foeInReach();
    swing(foe, 200.0f);
    View view = viewWith({foe});
    view.phase = HeroPhase::PreHit;
    check(Brain().step(view).maneuver == Maneuver::Sustain, "a started blow is finished");
    view.phase = HeroPhase::PostHit;
    Command release = Brain().step(view);
    check(release.maneuver == Maneuver::Release && release.keys == KeyNone, "leaves the recovery before a jump back");
    view.foes[0].parryable = true;
    check(Brain().step(view).maneuver == Maneuver::Parade, "recovery can be left for a parade");
    view.phase = HeroPhase::Staggered;
    check(Brain().step(view).keys == KeyNone, "a staggered hero presses nothing");
}

void testCounterattack() {
    Brain brain;
    View view = viewWith({foeInReach()});
    brain.onDefended(view.nowMs - 200);
    check(brain.step(view).reason == "counterattack" && brain.counters() == 1, "strikes back after a defence");
}

void testGroup() {
    Foe near = foeInReach(1), weak = foeInReach(2);
    near.gap = 100.0f;
    weak.gap = 110.0f;
    Brain brain;
    View view = viewWith({near, weak});
    check(brain.step(view).foe == 0, "takes the nearest foe");
    view.nowMs += 2000;
    view.foes[0].gap = 130.0f;
    check(brain.step(view).foe == 0 && brain.focusChanges() == 0, "does not switch for a small advantage");
    Foe flank = foeInReach(2);
    flank.bearing = 80.0f;
    check(Brain().step(viewWith({near, flank})).reason == "leaving_the_circle", "steps back before it is surrounded");
    Foe hidden = foeInReach(2);
    hidden.bearing = 150.0f;
    swing(hidden, 200.0f);
    const Maneuver maneuver = Brain().step(viewWith({near, hidden})).maneuver;
    check(maneuver != Maneuver::Parade && maneuver != Maneuver::JumpBack, "no parade against a blow from behind");
}

void testRanged() {
    Brain brain;
    Foe foe = foeInReach();
    foe.gap = 1200.0f;
    foe.heroReaches = false;
    View view = viewWith({foe});
    view.mode = Mode::Ranged;
    check(brain.step(view).keys == KeyAction, "holds ACTION to aim");
    view.aiming = true;
    view.nowMs += 16;
    check(brain.step(view).keys == KeyAction, "aims before the shot");
    view.nowMs += 500;
    const Command shot = brain.step(view);
    check(shot.started && shot.keys == (KeyAction | KeyForward), "shoots after aiming");
    view.lineOfSight = false;
    check(brain.step(view).maneuver == Maneuver::Approach, "moves when there is no line of sight");
}

void testMagicReleasesAction() {
    Brain brain;
    Foe foe = foeInReach();
    foe.gap = 900.0f;
    View view = viewWith({foe});
    view.mode = Mode::Magic;
    bool cast = false, released = false;
    for (int i = 0; i < 200; ++i, view.nowMs += 16) {
        const Command command = brain.step(view);
        cast = cast || command.keys == (KeyAction | KeyForward);
        released = released || (cast && command.keys == KeyNone);
    }
    check(cast && released, "invests in the spell and releases ACTION between spells");
}

void testCounterHitMetric() {
    // Every foe keeps its own time, so a blow against another foe is judged with that foe's time.
    check(isCounterHit(1, 1000, 1000) && isCounterHit(10, 1000, 2499) && isCounterHit(10, 1000, 2500), "damage within 1500 ms counts");
    check(!isCounterHit(10, 1000, 2501), "damage after 1501 ms does not count");
    check(!isCounterHit(0, 1000, 1100) && !isCounterHit(-1, 1000, 1100), "a blow without health loss does not count");
    check(!isCounterHit(10, 0, 1100), "damage to a foe that was not defended against does not count");
    check(!isCounterHit(10, 1000, 999), "a clock step back does not count");
}

}  // namespace

int main() {
    testCounterHitMetric();
    testNoFoe();
    testApproachAndTurn();
    testSideBlowKeepsAction();
    testForwardChainNeedsSkill();
    testCommitDistance();
    testStyleFollowsResults();
    testLostPress();
    testChain();
    testDefence();
    testDefenceOptions();
    testNeverInterruptsOwnBlow();
    testCounterattack();
    testGroup();
    testRanged();
    testMagicReleasesAction();
    std::printf("AutonomousCombat: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
