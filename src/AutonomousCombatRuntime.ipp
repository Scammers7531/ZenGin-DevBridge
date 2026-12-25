// v0.9.5 autonomous combat: engine adapter for the portable core in src/combat/AutonomousCombat.
// Included by Plugin.ipp after Lifecycle.ipp. It reads engine facts, gives the core's logical keys
// to the engine for one player AI frame and accounts for every blow the engine resolves.

namespace autonomous = devbridge::combat::autonomous;

enum class BlowOutcome { Open, Hit, Parried, Evaded, OutOfReach, Interrupted, Unresolved };

const char* toText(BlowOutcome outcome) {
    switch (outcome) {
        case BlowOutcome::Open: return "open";
        case BlowOutcome::Hit: return "hit";
        case BlowOutcome::Parried: return "parried";
        case BlowOutcome::Evaded: return "evaded";
        case BlowOutcome::OutOfReach: return "out_of_reach";
        case BlowOutcome::Interrupted: return "interrupted";
        case BlowOutcome::Unresolved: return "unresolved";
    }
    return "unknown";
}

// One blow, from the first animation frame that belongs to it to its resolution by the engine.
struct AutonomousBlow {
    bool active = false;
    int animation = 0;
    int combo = 0;
    float lastFrame = 0.0f;
    std::uint64_t startedAtMs = 0;
    std::uint64_t impactAtMs = 0;       // the hit frame has passed; reports may still follow
    float windupMs = 0.0f;
    float hitFrame = 0.0f, comboStart = 0.0f, comboEnd = 0.0f, impactFrame = 0.0f;
    float gapAtStart = 0.0f;
    float gapAtImpact = 0.0f;
    float rangeAtStart = 0.0f;
    bool reachedAtStart = false;
    bool reachedAtImpact = false;
    bool damage = false;
    bool parry = false;
    int loss = 0;
    autonomous::Maneuver heroManeuver = autonomous::Maneuver::Wait;
};

struct AutonomousFoe {
    int id = 0;
    std::string vobId;
    bool required = false;              // named in the request; the fight ends when all of these are beaten
    bool beaten = false;
    bool dead = false;
    AutonomousBlow blow;
    std::uint64_t defendedAtMs = 0;     // last blow of this foe that the hero parried or evaded
    std::uint64_t ownHitAtMs = 0;
};

struct AutonomousMetrics {
    int blowsStarted = 0, blowsLanded = 0, blowsParriedByFoe = 0, blowsMissed = 0;
    int foeBlows = 0, foeHits = 0, parries = 0, evasions = 0, outOfReach = 0, interrupted = 0, unresolved = 0;
    int counterHits = 0, damageDealt = 0, damageTaken = 0, chains = 0, shots = 0, casts = 0;
    int detours = 0, stalls = 0, weaponSwitches = 0, joinedFoes = 0;
    std::uint64_t frames = 0;
};

struct AutonomousRuntime {
    autonomous::Brain brain;
    autonomous::Mode mode = autonomous::Mode::Melee;
    autonomous::Command command;
    AutonomousMetrics metrics;
    std::vector<AutonomousFoe> foes;
    AutonomousBlow ownBlow;
    int ownBlowFoe = 0;
    int nextFoeId = 1;
    std::uint64_t pressedAtMs = 0;
    std::uint64_t drawSubmittedAtMs = 0;
    int drawAttempts = 0;
    std::uint64_t nextThreatScanAtMs = 0;
    std::uint64_t nextSurroundingsAtMs = 0;
    bool backBlocked = false, leftBlocked = false, rightBlocked = false, lineOfSight = true;
    // Approach around obstacles.
    std::unique_ptr<nav::LocalPlanner> planner;
    std::vector<zVEC3> route;
    std::size_t routeIndex = 0;
    std::uint64_t nextRouteCheckAtMs = 0;
    zVEC3 stallPosition;
    std::uint64_t stallSinceMs = 0;
    float bestGap = std::numeric_limits<float>::infinity();
    int spellId = 0;
    int manaBeforeCast = -1, observedSpellCost = 0;
    std::uint64_t windowInactiveSinceMs = 0;
};
AutonomousRuntime autonomousRuntime;

oCNpc* autonomousNpc(const AutonomousFoe& foe, zCWorld* world) {
    zCVob* vob = resolveTrackedVobHandle(foe.vobId, world);
    return vob && classIsOrDerives(vob, oCNpc::classDef) ? static_cast<oCNpc*>(vob) : nullptr;
}

struct AutonomousSwing {
    bool active = false;                // a blow animation is playing
    bool canHit = false;                // the engine has not resolved it yet
    int animation = 0, combo = 0;
    float frame = 0.0f, hitFrame = 0.0f, comboStart = 0.0f, comboEnd = 0.0f, framesPerMs = 0.025f;
    float impactMs() const { return framesPerMs > 0.0f ? (hitFrame - frame) / framesPerMs : 0.0f; }
};

AutonomousSwing readAutonomousSwing(oCNpc* npc) {
    AutonomousSwing swing;
    oCAniCtrl_Human* control = npc ? npc->GetAnictrl() : nullptr;
    zCModel* model = npc ? npc->GetModel() : nullptr;
    if (!control || !model || control->hitAniID < 0 || control->hitGraphical) return swing;
    zCModelAniActive* active = model->GetActiveAni(control->hitAniID);
    if (!active || !active->protoAni || control->comboNr < 0 || control->comboNr >= ANI_MAX_HIT)
        return swing;
    const auto& info = control->comboInfo[control->comboNr];
    swing.active = true;
    swing.canHit = control->comboCanHit != 0;
    swing.animation = control->hitAniID;
    swing.combo = control->comboNr;
    swing.frame = active->actFrame;
    swing.hitFrame = static_cast<float>(info.hitOptFrame);
    swing.comboStart = static_cast<float>(info.comboStartFrame);
    swing.comboEnd = static_cast<float>(info.comboEndFrame);
    const float rate = std::abs(active->protoAni->fpsRate);
    if (std::isfinite(rate) && rate > 0.0f) swing.framesPerMs = rate < 1.0f ? rate : rate / 1000.0f;
    return swing;
}

std::string activeParadeName(oCAniCtrl_Human* control) {
    zCModelAniActive* parade = control ? control->IsParadeRunning() : nullptr;
    return parade && parade->protoAni ? std::string(parade->protoAni->GetAniName().ToChar()) : std::string();
}

autonomous::HeroPhase readHeroPhase(oCNpc* player, const AutonomousSwing& swing) {
    using autonomous::HeroPhase;
    const int body = player->GetBodyState() & devbridge::gameplay::kBsOnlyState;
    if (body == devbridge::gameplay::kBsStumble || body == devbridge::gameplay::kBsFall) return HeroPhase::Staggered;
    const std::string parade = activeParadeName(player->GetAnictrl());
    if (!parade.empty()) return parade.find("JUMP") != std::string::npos ? HeroPhase::JumpBack : HeroPhase::Parade;
    if (!swing.active) return HeroPhase::Free;
    // With an untrained hero the combo window opens before the hit frame. A side blow is resolved only
    // while ACTION is held, so the blow stays in this phase until the engine has resolved it.
    if (swing.canHit || swing.frame < swing.comboStart) return HeroPhase::PreHit;
    return swing.frame <= swing.comboEnd ? HeroPhase::ComboWindow : HeroPhase::PostHit;
}

AutonomousFoe* findAutonomousFoe(oCNpc* npc) {
    if (!npc) return nullptr;
    const auto handle = vobHandleRegistry.byPointer.find(npc);
    if (handle == vobHandleRegistry.byPointer.end()) return nullptr;
    for (AutonomousFoe& foe : autonomousRuntime.foes) if (foe.vobId == handle->second) return &foe;
    return nullptr;
}

bool autonomousCombatActive() { return pendingCombatController.active && pendingCombatController.autonomous; }

void resolveFoeBlow(AutonomousFoe& foe, std::uint64_t now, BlowOutcome outcome) {
    AutonomousRuntime& run = autonomousRuntime;
    AutonomousMetrics& m = run.metrics;
    ++m.foeBlows;
    if (outcome == BlowOutcome::Hit) ++m.foeHits;
    else if (outcome == BlowOutcome::Parried) ++m.parries;
    else if (outcome == BlowOutcome::Evaded) ++m.evasions;
    else if (outcome == BlowOutcome::OutOfReach) ++m.outOfReach;
    else if (outcome == BlowOutcome::Interrupted) ++m.interrupted;
    else ++m.unresolved;
    if (outcome == BlowOutcome::Parried || outcome == BlowOutcome::Evaded) {
        foe.defendedAtMs = now;
        run.brain.onDefended(now);
        pendingCombatController.lastProgressAtMs = now;
    }
    if (outcome == BlowOutcome::Parried) ++pendingCombatController.blockParryEffects;
    appendRuntimeEvent("combat.blow_resolved", {{"combat_id", pendingCombatController.combatId},
        {"attacker_vob_id", foe.vobId}, {"defender", "player"}, {"outcome", toText(outcome)},
        {"hp_loss", foe.blow.loss}, {"windup_ms", foe.blow.windupMs},
        {"gap_at_start", foe.blow.gapAtStart}, {"gap_at_impact", foe.blow.gapAtImpact},
        {"reach_at_start", foe.blow.reachedAtStart}, {"reach_at_impact", foe.blow.reachedAtImpact},
        {"foe_range", foe.blow.rangeAtStart},
        {"combo", foe.blow.combo}, {"player_maneuver", std::string(toString(foe.blow.heroManeuver))}});
    foe.blow = AutonomousBlow{};
}

void trackFoeBlow(AutonomousFoe& foe, oCNpc* npc, oCNpc* player, std::uint64_t now, float gap, float range) {
    const AutonomousSwing swing = readAutonomousSwing(npc);
    AutonomousBlow& blow = foe.blow;
    const bool sameBlow = blow.active && swing.active && swing.animation == blow.animation &&
        swing.combo == blow.combo && swing.frame + 0.5f >= blow.lastFrame;
    if (blow.active && blow.impactAtMs == 0) {
        if (blow.damage || blow.parry || (sameBlow && (swing.frame >= swing.hitFrame || !swing.canHit))) {
            blow.impactAtMs = now;
            blow.gapAtImpact = gap;
            blow.reachedAtImpact = gap <= range;
            blow.heroManeuver = autonomousRuntime.command.maneuver;
            if (!activeParadeName(player->GetAnictrl()).empty())
                blow.heroManeuver = activeParadeName(player->GetAnictrl()).find("JUMP") != std::string::npos ?
                    autonomous::Maneuver::JumpBack : autonomous::Maneuver::Parade;
        } else if (!sameBlow) {
            const bool byHero = foe.ownHitAtMs != 0 && now - foe.ownHitAtMs < 500;
            resolveFoeBlow(foe, now, byHero ? BlowOutcome::Interrupted : BlowOutcome::Unresolved);
        }
    }
    // Damage and parry reports arrive from their own hooks in the same or the next frame.
    if (blow.active && blow.impactAtMs != 0 && (blow.damage || blow.parry || now >= blow.impactAtMs + 60 || !sameBlow)) {
        // A blow that goes wide during a parade is not an evasion; a parade counts only when the engine confirms it.
        const bool defended = blow.heroManeuver == autonomous::Maneuver::JumpBack ||
            blow.heroManeuver == autonomous::Maneuver::Strafe;
        resolveFoeBlow(foe, now, blow.damage ? BlowOutcome::Hit : blow.parry ? BlowOutcome::Parried :
            defended && blow.reachedAtStart ? BlowOutcome::Evaded : BlowOutcome::OutOfReach);
        blow.animation = swing.animation;       // do not count the rest of this animation again
        blow.combo = swing.combo;
        blow.lastFrame = swing.frame;
    }
    if (!blow.active && swing.active && swing.canHit && swing.frame < swing.hitFrame && npc->enemy == player &&
        !(blow.animation == swing.animation && blow.combo == swing.combo && swing.frame >= blow.lastFrame && blow.lastFrame > 0.0f)) {
        blow = AutonomousBlow{};
        blow.active = true;
        blow.animation = swing.animation;
        blow.combo = swing.combo;
        blow.startedAtMs = now;
        blow.windupMs = swing.impactMs();
        blow.gapAtStart = gap;
        blow.rangeAtStart = range;
        blow.reachedAtStart = gap <= range + 90.0f;     // foes step forward during the blow
    }
    if (blow.active) blow.lastFrame = swing.frame;
    else if (!swing.active) blow.lastFrame = 0.0f;
}

void trackOwnBlow(oCNpc* player, const AutonomousSwing& swing, std::uint64_t now) {
    const auto focusGap = [player] {
        float gap = 0.0f;
        zCVob* focus = player->GetFocusVob();
        return focus && (player->IsInFightRange(focus, gap), std::isfinite(gap)) ? gap : 0.0f;
    };
    AutonomousRuntime& run = autonomousRuntime;
    AutonomousBlow& blow = run.ownBlow;
    const bool sameBlow = blow.active && swing.active && swing.animation == blow.animation &&
        swing.combo == blow.combo && swing.frame + 0.5f >= blow.lastFrame;
    if (blow.active && blow.impactAtMs == 0) {
        if (blow.damage || blow.parry || (sameBlow && (swing.frame >= swing.hitFrame || !swing.canHit))) {
            blow.impactAtMs = now;
            blow.impactFrame = swing.frame;
            blow.gapAtImpact = focusGap();
            blow.heroManeuver = run.command.maneuver;
            if (blow.combo == 0) run.brain.onOwnImpact(now);
        }
    }
    if (blow.active && (blow.impactAtMs ? (blow.damage || blow.parry || now >= blow.impactAtMs + 60 || !sameBlow) : !sameBlow)) {
        const char* outcome = blow.damage ? "hit" : blow.parry ? "parried" : blow.impactAtMs ? "missed" : "aborted";
        if (blow.damage) ++run.metrics.blowsLanded;
        else if (blow.parry) ++run.metrics.blowsParriedByFoe;
        else ++run.metrics.blowsMissed;
        appendRuntimeEvent("combat.blow_resolved", {{"combat_id", pendingCombatController.combatId},
            {"attacker", "player"}, {"outcome", outcome}, {"hp_loss", blow.loss}, {"combo", blow.combo},
            {"windup_ms", blow.windupMs}, {"gap_at_start", blow.gapAtStart},
            {"gap_at_impact", blow.gapAtImpact}, {"hit_frame", blow.hitFrame}, {"impact_frame", blow.impactFrame},
            {"combo_window", {blow.comboStart, blow.comboEnd}}, {"player_maneuver", std::string(toString(blow.heroManeuver))},
            {"style", std::string(toString(run.command.style))}});
        if (blow.impactAtMs && !blow.parry) run.brain.onOwnBlow(blow.damage);
        const AutonomousBlow previous = blow;
        blow = AutonomousBlow{};
        blow.animation = previous.animation; blow.combo = previous.combo; blow.lastFrame = swing.frame;
    }
    // A jump back uses the same animation slot but is not a blow.
    if (!blow.active && swing.active && swing.canHit && swing.frame < swing.hitFrame && activeParadeName(player->GetAnictrl()).empty() &&
        !(blow.animation == swing.animation && blow.combo == swing.combo && swing.frame >= blow.lastFrame && blow.lastFrame > 0.0f)) {
        blow = AutonomousBlow{};
        blow.active = true;
        blow.animation = swing.animation;
        blow.combo = swing.combo;
        blow.startedAtMs = now;
        blow.windupMs = swing.impactMs();
        blow.gapAtStart = focusGap();
        blow.hitFrame = swing.hitFrame;
        blow.comboStart = swing.comboStart;
        blow.comboEnd = swing.comboEnd;
        ++run.metrics.blowsStarted;
        ++pendingCombatController.attackAttempts;
    }
    if (blow.active) blow.lastFrame = swing.frame;
    else if (!swing.active) blow.lastFrame = 0.0f;
}

// Called by the OnDamage hook after the engine has applied the damage.
void autonomousOnDamage(oCNpc* victim, oCNpc* attacker, int loss) {
    if (!autonomousCombatActive()) return;
    AutonomousRuntime& run = autonomousRuntime;
    oCNpc* player = pendingCombatController.player;
    const std::uint64_t now = unixTimeMs();
    if (victim == player) {
        run.metrics.damageTaken += std::max(0, loss);
        if (AutonomousFoe* foe = findAutonomousFoe(attacker); foe && foe->blow.active) {
            foe->blow.damage = true;
            foe->blow.loss = loss;
        }
    } else if (attacker == player) {
        AutonomousFoe* foe = findAutonomousFoe(victim);
        if (!foe) return;
        run.ownBlow.damage = true;
        run.ownBlow.loss = loss;
        foe->ownHitAtMs = now;
        run.metrics.damageDealt += std::max(0, loss);
        if (loss > 0) {
            if (foe->required) ++pendingCombatController.targetHits;
            pendingCombatController.lastProgressAtMs = now;
        }
        if (autonomous::isCounterHit(loss, foe->defendedAtMs, now)) {
            ++run.metrics.counterHits;
            foe->defendedAtMs = 0;
        }
    }
}

// The engine calls StartParadeEffects on the controller of the ATTACKER and passes the defender.
void autonomousOnParry(oCNpc* attacker, oCNpc* defender) {
    if (!attacker || !defender) return;
    if (defender == oCNpc::player && attacker != defender) {
        appendRuntimeEvent("combat.player_parry_confirmed", {
            {"source", "oCAniCtrl_Human::StartParadeEffects"}, {"attacker_vob_id", vobHandle(attacker)},
            {"attacker_name", vobNameUtf8(attacker)}, {"player_health", defender->GetAttribute(NPC_ATR_HITPOINTS)}});
    }
    if (!autonomousCombatActive()) return;
    if (defender == pendingCombatController.player) {
        if (AutonomousFoe* foe = findAutonomousFoe(attacker); foe && foe->blow.active) foe->blow.parry = true;
    } else if (attacker == pendingCombatController.player) {
        autonomousRuntime.ownBlow.parry = true;
    }
}

void addAutonomousFoe(const std::string& id, bool required) {
    AutonomousRuntime& run = autonomousRuntime;
    for (AutonomousFoe& foe : run.foes) if (foe.vobId == id) { foe.required = foe.required || required; return; }
    if (run.foes.size() >= 12) return;
    AutonomousFoe foe;
    foe.id = run.nextFoeId++;
    foe.vobId = id;
    foe.required = required;
    run.foes.push_back(std::move(foe));
}

// Foes that were not named in the request but already fight the hero must be considered in defence.
void scanAutonomousThreats(oCNpc* player, zCWorld* world, std::uint64_t now) {
    AutonomousRuntime& run = autonomousRuntime;
    if (now < run.nextThreatScanAtMs) return;
    run.nextThreatScanAtMs = now + 700;
    int visited = 0;
    for (zCListSort<oCNpc>* node = static_cast<oCWorld*>(world)->voblist_npcs ?
            static_cast<oCWorld*>(world)->voblist_npcs->next : nullptr;
         node && visited < 4096; node = node->next, ++visited) {
        oCNpc* npc = node->data;
        if (!npc || npc == player || npc->enemy != player || !npc->homeWorld || npc->IsDead() || npc->IsUnconscious())
            continue;
        if (player->GetDistanceToVob(*npc) > 1500.0f || findAutonomousFoe(npc) || !npc->IsHostile(player)) continue;
        const std::size_t before = run.foes.size();
        addAutonomousFoe(vobHandle(npc), false);
        if (run.foes.size() > before) {
            ++run.metrics.joinedFoes;
            appendRuntimeEvent("combat.threat_registered", {{"combat_id", pendingCombatController.combatId},
                {"target_vob_id", run.foes.back().vobId}, {"source", "autonomous_scan"}, {"status", "observed"}});
        }
    }
}

void sampleAutonomousSurroundings(oCNpc* player, oCNpc* focus, zCWorld* world, std::uint64_t now) {
    AutonomousRuntime& run = autonomousRuntime;
    if (now < run.nextSurroundingsAtMs) return;
    run.nextSurroundingsAtMs = now + 220;
    const zVEC3 position = vobPosition(player);
    zVEC3 ahead;
    if (!unitHorizontalDirection(player->GetAtVectorWorld(), ahead)) return;
    const auto free = [&](float x, float z, float length) {
        return navigationSegment(world, position, zVEC3(position.n[0] + x * length, position.n[1], position.n[2] + z * length));
    };
    run.backBlocked = !free(-ahead.n[0], -ahead.n[2], 190.0f);
    run.leftBlocked = !free(-ahead.n[2], ahead.n[0], 130.0f);
    run.rightBlocked = !free(ahead.n[2], -ahead.n[0], 130.0f);
    run.lineOfSight = !focus || player->FreeLineOfSight(focus) != 0;
}

// Heading for this frame while the hero runs to a foe. A straight way is used whenever it is walkable.
zVEC3 autonomousApproachPoint(oCNpc* player, oCNpc* foe, float gap, zCWorld* world, std::uint64_t now) {
    AutonomousRuntime& run = autonomousRuntime;
    const zVEC3 position = vobPosition(player), goal = vobPosition(foe);
    if (gap < 180.0f) { run.route.clear(); run.planner.reset(); return goal; }
    if (run.planner) {
        const auto status = run.planner->step([world](const nav::Vec3& a, const nav::Vec3& b, nav::Vec3& end) {
            zVEC3 grounded;
            if (!navigationSegment(world, zVEC3(a.x, a.y, a.z), zVEC3(b.x, b.y, b.z), &grounded)) return false;
            end = navigationVec(grounded);
            return true;
        }, 4);
        if (status == nav::LocalPlanner::Status::Found) {
            run.route.clear();
            for (const nav::Vec3& point : run.planner->path()) run.route.emplace_back(point.x, point.y, point.z);
            run.routeIndex = 0;
            ++run.metrics.detours;
            run.planner.reset();
        } else if (status == nav::LocalPlanner::Status::Exhausted) {
            run.planner.reset();
            // No way around within the local grid: follow the game's own waypoint network.
            const WaynetPathSearchResult path = waynetPathBetween(world, position, goal, player);
            run.route.clear();
            for (zCWaypoint* waypoint : path.waypoints) if (waypoint) run.route.push_back(waypoint->GetPositionWorld());
            run.routeIndex = 0;
            run.nextRouteCheckAtMs = now + 2500;
            if (!run.route.empty()) ++run.metrics.detours;
        }
    }
    if (now >= run.nextRouteCheckAtMs) {
        run.nextRouteCheckAtMs = now + 300;
        const bool straight = navigationSegment(world, position, navigationToward(position, goal, std::min(600.0f, gap)));
        if (straight) { run.route.clear(); run.planner.reset(); }
        else if (!run.planner && run.routeIndex >= run.route.size()) {
            const zVEC3 local = navigationToward(position, goal, std::min(1100.0f, navigationHorizontal(position, goal)));
            run.planner = std::make_unique<nav::LocalPlanner>(navigationVec(position), navigationVec(local), 130.0);
        }
    }
    while (run.routeIndex < run.route.size() && navigationHorizontal(position, run.route[run.routeIndex]) < 85.0f)
        ++run.routeIndex;
    return run.routeIndex < run.route.size() ? run.route[run.routeIndex] : goal;
}

// Turns with a limited speed. The hero never snaps to a new direction. Returns the angle to the point
// in degrees before this step.
float turnAutonomousHero(oCNpc* player, const zVEC3& point) {
    const zVEC3 position = vobPosition(player);
    zVEC3 wanted, ahead;
    if (!unitHorizontalDirection(zVEC3(point.n[0] - position.n[0], 0.0f, point.n[2] - position.n[2]), wanted) ||
        !unitHorizontalDirection(player->GetAtVectorWorld(), ahead)) return 0.0f;
    const float cross = ahead.n[2] * wanted.n[0] - ahead.n[0] * wanted.n[2];
    const float dot = ahead.n[0] * wanted.n[0] + ahead.n[2] * wanted.n[2];
    const float angle = std::atan2(cross, dot);
    const float elapsed = ztimer ? std::clamp(ztimer->frameTimeFloat, 1.0f, 60.0f) : 16.0f;
    const float limit = 0.0063f * elapsed;          // about 360 degrees per second
    const float turn = std::clamp(angle, -limit, limit);
    if (std::abs(turn) < 0.002f) return 0.0f;
    const float c = std::cos(turn), s = std::sin(turn);
    player->SetHeadingAtWorld(zVEC3(ahead.n[0] * c + ahead.n[2] * s, 0.0f, ahead.n[2] * c - ahead.n[0] * s));
    return std::abs(angle) * 57.29578f;
}

float autonomousBearing(oCNpc* player, oCNpc* npc) {
    const zVEC3 a = vobPosition(player), b = vobPosition(npc);
    zVEC3 wanted, ahead;
    if (!unitHorizontalDirection(zVEC3(b.n[0] - a.n[0], 0.0f, b.n[2] - a.n[2]), wanted) ||
        !unitHorizontalDirection(player->GetAtVectorWorld(), ahead)) return 0.0f;
    return std::atan2(ahead.n[2] * wanted.n[0] - ahead.n[0] * wanted.n[2],
        ahead.n[0] * wanted.n[0] + ahead.n[2] * wanted.n[2]) * 57.29578f;
}

bool autonomousWeaponReady(oCNpc* player, autonomous::Mode mode) {
    const int weapon = player->GetWeaponMode();
    if (mode == autonomous::Mode::Ranged) return weapon == NPC_WEAPON_BOW || weapon == NPC_WEAPON_CBOW;
    if (mode == autonomous::Mode::Magic) return weapon == NPC_WEAPON_MAG;
    return weapon >= NPC_WEAPON_FIST && weapon <= NPC_WEAPON_2HS;
}

// Draws the weapon that the mode needs through the engine's own weapon messages.
void requestAutonomousWeapon(oCNpc* player, std::uint64_t now) {
    AutonomousRuntime& run = autonomousRuntime;
    if (now < run.drawSubmittedAtMs + 2600 || run.drawAttempts >= 8) return;
    zCEventManager* events = player->GetEM();
    if (!events) return;
    run.drawSubmittedAtMs = now;
    ++run.drawAttempts;
    const int current = player->GetWeaponMode();
    const char* source = "oCMsgWeapon::EV_DRAWWEAPON";
    if (npcWeaponModeIsDrawn(current)) {
        // Put the wrong weapon away first; the next call draws the right one.
        events->OnMessage(zNEW(oCMsgWeapon(oCMsgWeapon::EV_REMOVEWEAPON, 0, 0)), player);
        run.drawSubmittedAtMs = now - 1700;
        ++run.metrics.weaponSwitches;
        source = "oCMsgWeapon::EV_REMOVEWEAPON";
    } else if (run.mode == autonomous::Mode::Magic) {
        player->ReadySpell(run.spellId, 0);
        source = "oCNpc::ReadySpell";
    } else {
        int target = 0;
        if (run.mode == autonomous::Mode::Ranged) {
            oCItem* ranged = player->GetEquippedRangedWeapon();
            target = ranged && ranged->HasFlag(ITM_FLAG_CROSSBOW) ? NPC_WEAPON_CBOW : NPC_WEAPON_BOW;
        } else if (!player->GetEquippedMeleeWeapon()) {
            target = NPC_WEAPON_FIST;
        }
        events->OnMessage(zNEW(oCMsgWeapon(oCMsgWeapon::EV_DRAWWEAPON, target, 0)), player);
    }
    appendRuntimeEvent("combat.weapon_message_submitted", {{"combat_id", pendingCombatController.combatId},
        {"source", source}, {"weapon_mode", current}});
}

// A bow without arrows and a spell without mana cannot win; the fight goes on with the melee weapon or fists.
void updateAutonomousMode(oCNpc* player) {
    AutonomousRuntime& run = autonomousRuntime;
    const char* reason = nullptr;
    if (run.mode == autonomous::Mode::Ranged) {
        if (!player->HasRangedWeaponAndAmmo()) reason = "no_ammunition";
    } else if (run.mode == autonomous::Mode::Magic) {
        const int mana = player->GetAttribute(NPC_ATR_MANA);
        if (run.manaBeforeCast > mana) run.observedSpellCost = std::max(run.observedSpellCost, run.manaBeforeCast - mana);
        run.manaBeforeCast = mana;
        if (mana <= 0 || mana < run.observedSpellCost) reason = "no_mana";
    }
    if (!reason) return;
    run.mode = autonomous::Mode::Melee;
    run.drawAttempts = 0;
    run.drawSubmittedAtMs = 0;
    appendRuntimeEvent("combat.weapon_fallback", {{"combat_id", pendingCombatController.combatId},
        {"reason", reason}, {"weapon", "melee"}});
}

// Runs once per player AI frame, before the engine reads the input. Returns the keys for this frame.
unsigned prepareAutonomousFrame(oCNpc* player, zCWorld* world) {
    AutonomousRuntime& run = autonomousRuntime;
    PendingCombatController& combat = pendingCombatController;
    const std::uint64_t now = unixTimeMs();
    ++run.metrics.frames;
    ++combat.controlAiFrames;
    if (combatControlsBlocked(player)) { run.command = {}; return 0; }
    scanAutonomousThreats(player, world, now);

    const AutonomousSwing own = readAutonomousSwing(player);
    trackOwnBlow(player, own, now);

    updateAutonomousMode(player);
    autonomous::View view;
    view.nowMs = now;
    view.mode = run.mode;
    view.health = player->GetAttribute(NPC_ATR_HITPOINTS);
    view.healthMax = std::max(1, player->GetAttribute(NPC_ATR_HITPOINTSMAX));
    view.phase = readHeroPhase(player, own);
    view.comboStep = own.active ? own.combo : 0;
    if (oCAniCtrl_Human* control = player->GetAnictrl()) {
        view.comboMax = std::max(1, control->comboMax);
        view.aiming = control->IsAiming() != 0;
    }
    const int weapon = player->GetWeaponMode();
    view.melee = weapon == NPC_WEAPON_1HS || weapon == NPC_WEAPON_2HS || weapon == NPC_WEAPON_DAG;

    std::vector<oCNpc*> npcs;
    view.foes.reserve(run.foes.size());
    npcs.reserve(run.foes.size());
    for (AutonomousFoe& entry : run.foes) {
        oCNpc* npc = autonomousNpc(entry, world);
        if (!npc || npc->IsDead() || npc->IsUnconscious()) {
            if (npc) entry.beaten = true;
            entry.blow = AutonomousBlow{};
            continue;
        }
        autonomous::Foe foe;
        foe.id = entry.id;
        foe.health = npc->GetAttribute(NPC_ATR_HITPOINTS);
        float heroGap = std::numeric_limits<float>::infinity(), foeGap = heroGap;
        foe.heroReaches = player->IsInFightRange(npc, heroGap) != 0;
        npc->IsInFightRange(player, foeGap);
        foe.gap = std::isfinite(heroGap) ? heroGap : player->GetDistanceToVob(*npc);
        foe.heroRange = static_cast<float>(player->GetFightRange());
        const float range = static_cast<float>(npc->GetFightRange());
        foe.foeRange = std::isfinite(foeGap) ? range - foeGap + foe.gap : range;
        foe.heroFaces = player->IsInFightFocus(npc) != 0;
        foe.bearing = autonomousBearing(player, npc);
        foe.targetsHero = npc->enemy == player;
        trackFoeBlow(entry, npc, player, now, foe.gap, foe.foeRange);
        const AutonomousSwing swing = readAutonomousSwing(npc);
        foe.swinging = entry.blow.active && entry.blow.impactAtMs == 0 && swing.active && swing.canHit;
        foe.impactMs = foe.swinging ? swing.impactMs() : std::numeric_limits<float>::infinity();
        const int foeWeapon = npc->GetWeaponMode();
        foe.parryable = npc->IsHuman() || foeWeapon > NPC_WEAPON_FIST;
        foe.parading = !activeParadeName(npc->GetAnictrl()).empty();
        view.foes.push_back(foe);
        npcs.push_back(npc);
    }
    if (view.foes.empty()) { run.command = {}; return 0; }

    if (!autonomousWeaponReady(player, run.mode)) {
        view.phase = autonomous::HeroPhase::Drawing;
        requestAutonomousWeapon(player, now);
    } else {
        run.drawAttempts = 0;
    }
    view.backBlocked = run.backBlocked;
    view.leftBlocked = run.leftBlocked;
    view.rightBlocked = run.rightBlocked;
    view.lineOfSight = run.lineOfSight;

    const autonomous::Command command = run.brain.step(view);
    run.command = command;
    if (command.foe < 0) return 0;
    oCNpc* focus = npcs[static_cast<std::size_t>(command.foe)];
    const autonomous::Foe& seen = view.foes[static_cast<std::size_t>(command.foe)];
    combat.target = focus;
    combat.targetVobId = vobHandle(focus);
    combat.actionState = std::string("autonomous_") + std::string(toString(command.maneuver));
    combat.lastDecision = std::string(toString(command.maneuver));
    combat.lastDecisionReason = std::string(command.reason);
    if (player->enemy != focus) player->SetEnemy(focus);
    if (player->GetFocusVob() != focus) player->SetFocusVob(focus);
    sampleAutonomousSurroundings(player, focus, world, now);

    const bool approaching = command.maneuver == autonomous::Maneuver::Approach;
    unsigned keys = command.keys;
    bool turning = false;
    if (approaching) {
        const zVEC3 point = autonomousApproachPoint(player, focus, seen.gap, world, now);
        // Running through a sharp turn cuts the corner of the obstacle that the route avoids.
        turning = turnAutonomousHero(player, point) > 40.0f;
        if (turning) keys &= ~static_cast<unsigned>(autonomous::KeyForward);
        else keys |= autonomous::KeyForward;
    }
    else if (view.phase == autonomous::HeroPhase::Free || view.phase == autonomous::HeroPhase::PreHit ||
             view.phase == autonomous::HeroPhase::Drawing)
        turnAutonomousHero(player, vobPosition(focus));

    // A hero who presses a way without moving is stuck; a side step changes the geometry.
    const zVEC3 position = vobPosition(player);
    if (!approaching || turning || navigationHorizontal(position, run.stallPosition) > 45.0f) {
        run.stallPosition = position;
        run.stallSinceMs = now;
    } else if (now - run.stallSinceMs > 900) {
        ++run.metrics.stalls;
        appendRuntimeEvent("combat.approach_stalled", {{"combat_id", combat.combatId}, {"position", vec(position)},
            {"target_vob_id", combat.targetVobId}, {"gap", seen.gap}, {"route_points", run.route.size()},
            {"route_index", run.routeIndex}, {"next_point", run.routeIndex < run.route.size() ?
                json(vec(run.route[run.routeIndex])) : json(nullptr)}});
        run.stallSinceMs = now;
        run.route.clear();
        run.planner.reset();
        run.nextRouteCheckAtMs = 0;
        run.brain.nudge(now);
    }
    if (seen.gap + 40.0f < run.bestGap) { run.bestGap = seen.gap; combat.lastProgressAtMs = now; }

    if (command.started) {
        using autonomous::Maneuver;
        if (command.maneuver == Maneuver::Chain) ++run.metrics.chains;
        if (command.maneuver == Maneuver::Shoot) { ++run.metrics.shots; ++combat.attackAttempts; }
        if (command.maneuver == Maneuver::Cast) { ++run.metrics.casts; ++combat.attackAttempts; }
        if (command.maneuver == Maneuver::Parade) ++combat.blockAttempts;
        if (command.maneuver == Maneuver::JumpBack) ++combat.tacticalDodges;
        appendRuntimeEvent("combat.autonomous_maneuver", {{"combat_id", combat.combatId},
            {"maneuver", std::string(toString(command.maneuver))}, {"style", std::string(toString(command.style))},
            {"reason", std::string(command.reason)}, {"target_vob_id", combat.targetVobId}, {"gap", seen.gap},
            {"bearing", seen.bearing}, {"incoming_impact_ms", std::isfinite(seen.impactMs) ? json(seen.impactMs) : json(nullptr)},
            {"combo", view.comboStep}, {"combo_max", view.comboMax}, {"player_phase", std::string(toString(view.phase))}});
    }
    return keys;
}

// The engine first runs the AI of every object and only then, in the same frame, the queued messages
// (zCEventManager::DoFrameActivity). EV_ATTACKLEFT and EV_ATTACKRIGHT read ACTION there, so the keys must
// stay set after DoAI. The engine clears injected states itself when it reads the input of the next frame.
void setAutonomousKeys(unsigned keys) {
    static constexpr struct { unsigned key; unsigned short game; } map[] = {
        {autonomous::KeyAction, GAME_ACTION}, {autonomous::KeyForward, GAME_UP}, {autonomous::KeyBack, GAME_DOWN},
        {autonomous::KeyLeft, GAME_LEFT}, {autonomous::KeyRight, GAME_RIGHT},
        {autonomous::KeyStrafeLeft, GAME_STRAFELEFT}, {autonomous::KeyStrafeRight, GAME_STRAFERIGHT}};
    if (!zinput) return;
    for (const auto& entry : map) zinput->SetState(entry.game, keys & entry.key ? 1 : 0);
}
bool runAutonomousCombatFrame(oCAIHuman* self, zCVob* vob, const std::function<void()>& engineAi) {
    PendingCombatController& combat = pendingCombatController;
    if (!autonomousCombatActive() || !self || !vob || !zinput || vob != combat.player || oCNpc::player != combat.player ||
        self != combat.player->human_ai || currentWorld() != combat.world ||
        combat.player->IsDead() || combat.player->IsUnconscious()) return false;
    unsigned keys = 0;
    {
        RuntimePerfScope timing(RuntimePerfMetric::AutonomousCombatFrame, true, true);
        keys = prepareAutonomousFrame(combat.player, combat.world);
    }
    setAutonomousKeys(keys);
    RuntimePerfScope engineTiming(RuntimePerfMetric::PlayerAiEngine, true, true);
    engineAi();
    return true;
}

json autonomousCombatSummary(const PendingCombatController& combat) {
    const AutonomousRuntime& run = autonomousRuntime;
    const AutonomousMetrics& m = run.metrics;
    int beaten = 0, required = 0;
    for (const AutonomousFoe& foe : run.foes) if (foe.required) { ++required; beaten += foe.beaten ? 1 : 0; }
    return {{"mode", "autonomous"},
        {"weapon", run.mode == autonomous::Mode::Ranged ? "ranged" : run.mode == autonomous::Mode::Magic ? "magic" : "melee"},
        {"last_decision", combat.lastDecision}, {"last_decision_reason", combat.lastDecisionReason},
        {"targets", required}, {"targets_beaten", beaten}, {"joined_foes", m.joinedFoes},
        {"own_blows", {{"started", m.blowsStarted}, {"landed", m.blowsLanded}, {"parried_by_foe", m.blowsParriedByFoe},
            {"missed", m.blowsMissed}, {"chained", m.chains}, {"lost_presses", run.brain.lostPresses()}}},
        {"foe_blows", {{"resolved", m.foeBlows}, {"hit", m.foeHits}, {"parried", m.parries}, {"evaded", m.evasions},
            {"out_of_reach", m.outOfReach}, {"interrupted", m.interrupted}, {"unresolved", m.unresolved}}},
        {"counterattack_hits", m.counterHits}, {"damage_dealt", m.damageDealt}, {"damage_taken", m.damageTaken},
        {"shots", m.shots}, {"casts", m.casts}, {"target_switches", run.brain.focusChanges()},
        {"weapon_switches", m.weaponSwitches}, {"detours", m.detours}, {"stalls", m.stalls}, {"ai_frames", m.frames}};
}

// Prepares the runtime for a new fight. Throws a request error when the weapon is not available.
void startAutonomousCombat(PendingCombatController& combat, oCNpc* player, const json& request,
                           const devbridge::combat::TacticalOptions& tactical) {
    autonomous::Options options;
    options.allowBlock = tactical.allowBlock;
    options.allowDodge = tactical.allowDodge;
    options.allowRetreat = tactical.allowRetreat;
    options.allowStrafe = tactical.allowStrafe;
    options.allowCombo = tactical.allowCombo;
    options.allowCounterattack = tactical.allowCounterattack;
    options.comboMaxSteps = tactical.comboMaxSteps;
    options.style = combat.attackStyle == "forward" ? 0 : combat.attackStyle == "left" ? 1 : combat.attackStyle == "right" ? 2 : 3;
    const std::string weapon = request.value("weapon", std::string("melee"));
    AutonomousRuntime next;
    next.brain = autonomous::Brain(options);
    if (weapon == "ranged") {
        // A drawn bow has left its slot and is reported only as the weapon in hand.
        const int drawn = player->GetWeaponMode();
        if (!player->GetEquippedRangedWeapon() && drawn != NPC_WEAPON_BOW && drawn != NPC_WEAPON_CBOW) fail("weapon_unavailable", "no ranged weapon is equipped");
        if (!player->HasRangedWeaponAndAmmo()) fail("weapon_unavailable", "the ranged weapon has no ammunition");
        next.mode = autonomous::Mode::Ranged;
    } else if (weapon == "magic") {
        oCMag_Book* book = player->GetSpellBook();
        oCSpell* spell = book && book->GetNoOfSpells() > 0 ? book->GetSelectedSpell() : nullptr;
        if (!spell && book && book->GetNoOfSpells() > 0) spell = book->GetSpell(0);
        if (!spell) fail("weapon_unavailable", "the spell book has no spell");
        next.spellId = spell->GetSpellID();
        next.mode = autonomous::Mode::Magic;
    } else if (weapon != "melee") {
        fail("invalid_request", "weapon must be melee, ranged, or magic");
    }
    autonomousRuntime = std::move(next);
    addAutonomousFoe(combat.targetVobId, true);
    for (const std::string& id : combat.extraTargetVobIds) addAutonomousFoe(id, true);
    autonomousRuntime.stallPosition = vobPosition(player);
    autonomousRuntime.stallSinceMs = unixTimeMs();
}

// Runs in the bridge pump: ends the fight. All fighting decisions belong to the AI frame.
void processAutonomousCombat(PendingCombatController& combat, oCNpc* player, std::uint64_t now) {
    AutonomousRuntime& run = autonomousRuntime;
    int open = 0, lost = 0;
    bool allDead = true;
    for (AutonomousFoe& foe : run.foes) {
        if (!foe.required) continue;
        if (foe.beaten) { allDead = allDead && foe.dead; continue; }
        oCNpc* npc = autonomousNpc(foe, combat.world);
        if (!npc) { ++lost; continue; }
        if (npc->IsDead() || npc->IsUnconscious()) { foe.beaten = true; foe.dead = npc->IsDead() != 0; allDead = allDead && foe.dead; continue; }
        ++open;
    }
    combat.lastPlayerHealth = player->GetAttribute(NPC_ATR_HITPOINTS);
    if (open == 0) {
        if (lost) finishCombatController(false, "target_lost");
        else finishCombatController(true, allDead ? "target_dead" : "target_unconscious");
        return;
    }
    // The same end conditions and reason names as in the other modes.
    devbridge::combat::TerminalInputs inputs;
    inputs.stopCondition = combat.stopCondition;
    inputs.targetHits = combat.targetHits;
    inputs.requiredHits = combat.requiredHits;
    inputs.playerHealth = combat.lastPlayerHealth;
    inputs.minimumPlayerHealth = combat.minimumPlayerHealth;
    inputs.nowMs = now;
    inputs.deadlineMs = combat.deadlineMs;
    inputs.lastProgressAtMs = combat.lastProgressAtMs;
    inputs.noProgressLimitMs = combat.noProgressLimitMs;
    const auto terminal = devbridge::combat::evaluateTerminal(inputs);
    if (terminal != devbridge::combat::TerminalReason::None) {
        finishCombatController(devbridge::combat::isSuccessfulTerminal(terminal),
            std::string(devbridge::combat::toReasonString(terminal)));
        return;
    }
    // The engine ignores the keys while another window is active; the hero would stand defenceless.
    if (gameWindowActive()) run.windowInactiveSinceMs = 0;
    else if (run.windowInactiveSinceMs == 0) run.windowInactiveSinceMs = now;
    else if (now - run.windowInactiveSinceMs > 5000) { finishCombatController(false, "input_unavailable"); return; }
    if (combat.attackAttempts > combat.maxAttackAttempts) finishCombatController(false, "max_attack_attempts");
}
