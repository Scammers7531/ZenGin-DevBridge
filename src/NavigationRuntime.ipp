// Navigation runs on the game thread. Geometry probes are spread over frames;
// no engine object is dereferenced after a world change or handle invalidation.
namespace nav = devbridge::navigation;

struct NavigationState {
    struct Sample {
        std::uint64_t elapsed;
        nav::Vec3 position, steering, heading;
        std::string phase;
        bool movementRequested;
    };
    bool active = false, follow = false, graphReady = false, graphFallback = false, probing = false, detouring = false;
    bool readinessKnown = false, interactionReady = false;
    bool interactionTarget = false, interactionGoalSet = false, interactionSearching = false;
    int interactionCandidate = 0, interactionAttempts = 0;
    zVEC3 interactionOrigin = zVEC3(0, 0, 0), interactionBest = zVEC3(0, 0, 0);
    float interactionCost = 0;
    bool interactionHasCandidate = false;
    std::vector<zVEC3> rejectedInteractionGoals;
    std::string mode, targetId, phase = "planning";
    zCWorld* world = nullptr;
    zCWayNet* net = nullptr;
    std::uint64_t worldGeneration = 0;
    std::vector<nav::MovingObstacle> obstacles;
    std::uint64_t obstacleSampleTime = 0, obstacleWaitSince = 0;
    int avoidanceSide = 0, avoidanceSteps = 0, obstacleSamples = 0;
    unsigned traversalStates = 0;
    zVEC3 goal = zVEC3(0, 0, 0), plannedGoal = zVEC3(0, 0, 0);
    zVEC3 steer = zVEC3(0, 0, 0), detour = zVEC3(0, 0, 0), localDestination = zVEC3(0, 0, 0);
    std::vector<zCWaypoint*> waypoints;
    std::unordered_map<zCWaypoint*, int> indices;
    std::unordered_map<int, zVEC3> projectedWaypoints;
    float playerOriginOffset = -1.0f;
    struct LinkProbe { int waypoint; bool goalSide; };
    std::vector<LinkProbe> linkProbes;
    std::set<int> indirectStarts, indirectGoals;
    std::set<int> checkedStarts, checkedGoals;
    zVEC3 linkStart = zVEC3(0, 0, 0), linkGoal = zVEC3(0, 0, 0);
    std::size_t linkProbeIndex = 0;
    bool linkProbesStarted = false, linkProbesReady = false, linkProbesExpanded = false;
    bool replanPending = false;
    std::string planFailure;
    std::string lastGeometryFailure;
    zVEC3 blockedFrom = zVEC3(0, 0, 0), blockedTo = zVEC3(0, 0, 0);
    nav::Graph graph;
    nav::PlanOptions options;
    std::set<int> excludedStarts;
    std::set<int> excludedGoals;
    zCWaypoint* explicitWaypoint = nullptr;
    std::vector<int> route;
    std::size_t graphIndex = 0, routeIndex = 0;
    std::unique_ptr<nav::FollowController> follower;
    bool followTargetPresentAtEnd = false;
    float followDistanceAtEnd = -1.0f;
    std::unique_ptr<nav::LocalPlanner> local;
    std::unique_ptr<nav::RouteTracker> tracker;
    nav::MotionWatchdog motion;
    nav::DetourHistory detourHistory;
    bool stallDetected = false, detourLoopDetected = false;
    std::vector<nav::Vec3> localPath;
    std::vector<Sample> samples;
    std::size_t localIndex = 0;
    std::uint64_t nextUpdate = 0, lastProgress = 0, followUntil = 0, nextTargetUpdate = 0, offRouteSince = 0;
    std::uint64_t nextSample = 0;
    float bestDistance = 0;
    int replans = 0, detours = 0, probes = 0, localExpanded = 0;
    nav::BodyProfile body;
    // A door is a passage. Its handle is re-resolved before every use; failed
    // doors are kept as identities and never dereferenced.
    std::string doorId;
    json passage;
    std::uint64_t doorSince = 0, doorSubmitted = 0;
    int doorAttempts = 0, doorsOpened = 0, obstacleDetours = 0;
    std::set<const void*> failedDoors;
    bool lockedDoorMet = false, detourAvoidsObstacles = false;
    // The goal point lies inside an object, for example a tree stump.
    bool goalOccupied = false;
    int arrivalCorrections = 0;
    // A ledge is climbed with the engine's own jump, only upwards to the goal's
    // floor and only after the engine confirms that it can be reached.
    enum class LedgePhase { None, Searching, Approach, Reach, Ready, Jump };
    LedgePhase ledgePhase = LedgePhase::None;
    std::unique_ptr<nav::LedgeScan> ledgeScan;
    std::vector<nav::Ledge> ledges;
    zVEC3 ledgeFoot = zVEC3(0, 0, 0), ledgeInward = zVEC3(0, 0, 0), ledgeStart = zVEC3(0, 0, 0);
    zVEC3 ledgeScanInward = zVEC3(0, 0, 0);
    json ledgeLog = json::array();
    std::uint64_t ledgeSince = 0;
    float ledgeLastHeight = 0;
    int ledgeAttempts = 0, ledgesClimbed = 0;
    bool ledgeSearched = false;
};
NavigationState navigation;
nav::Vec3 navigationVec(const zVEC3& p) { return {p.n[0], p.n[1], p.n[2]}; }
float navigationHorizontal(const zVEC3& a, const zVEC3& b) {
    const float x = a.n[0] - b.n[0], z = a.n[2] - b.n[2];
    return std::sqrt(x*x + z*z);
}
bool navigationGround(zCWorld* world, const zVEC3& at, float& height, float above = 110.0f) {
    const zVEC3 start(at.n[0], at.n[1] + above, at.n[2]);
    const zVEC3 ray(0, -240.0f - above, 0);
    ++navigation.probes;
    const int hit = world->TraceRayNearestHit(start, ray, static_cast<zCVob*>(nullptr),
        zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED | zTRACERAY_VOB_IGNORE);
    if (!hit || !world->traceRayReport.foundHit) return false;
    height = world->traceRayReport.foundIntersection.n[1];
    return std::isfinite(height);
}

// Doors need an interaction, not a detour. A locked door is passable only with
// its key: navigation never picks locks and never bypasses a story lock.
bool navigationDoorUsable(oCMobDoor* door, oCNpc* player) {
    if (!door || !player || navigation.failedDoors.count(door)) return false;
    const auto& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowWorldInteractions) return false;
    if (!door->locked) return true;
    const zSTRING key = door->keyInstance;
    return key.ToChar() && key.ToChar()[0] && player->IsInInv(key, 1) != nullptr;
}

oCMobDoor* navigationClosedDoor(zCVob* vob) {
    if (!vob || !classIsOrDerives(vob, oCMobDoor::classDef)) return nullptr;
    auto* door = static_cast<oCMobDoor*>(vob);
    // Some worlds place beds as oCMobDoor. Only a door scheme is a passage.
    const zSTRING scheme = door->GetScemeName();
    if (!scheme.ToChar() || _strnicmp(scheme.ToChar(), "DOOR", 4) != 0) return nullptr;
    return door->GetState() == 0 ? door : nullptr;
}

// Approximate short segment test. Rays are placed on the body, measured from
// the feet, with the engine's own step height and walkable slope. It is used
// for terrain outside authored WayNet edges; engine physics remains decisive.
bool navigationSegment(zCWorld* world, const zVEC3& from, const zVEC3& to,
                       zVEC3* grounded = nullptr, const char** failure = nullptr, bool centreOnly = false) {
    RuntimePerfScope timing(RuntimePerfMetric::NavigationGeometry);
    const auto reject = [failure](const char* reason) {
        if (failure) *failure = reason;
        return false;
    };
    const float length = navigationHorizontal(from, to);
    if (!std::isfinite(length) || length < 1.0f || length > 650.0f) return reject("segment_length");
    const float dx = (to.n[0] - from.n[0]) / length, dz = (to.n[2] - from.n[2]) / length;
    // Test the visual collision geometry. A tree's bounding box includes its
    // canopy and can cover hundreds of units of otherwise walkable ground.
    const int flags = zTRACERAY_VOB_IGNORE_NO_CD_DYN | zTRACERAY_STAT_POLY |
        zTRACERAY_POLY_2SIDED | zTRACERAY_VOB_IGNORE_CHARACTER | zTRACERAY_POLY_NORMAL;
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    const auto& body = navigation.body;
    struct BodyRay { float side, height; const char* failure; };
    const BodyRay rays[] = {{0.0f, body.middle(), "corridor_hit"}, {0.0f, body.low(), "low_obstacle"},
        {0.0f, body.high(), "upper_corridor_hit"}, {-35.0f, body.middle(), "corridor_hit"},
        {35.0f, body.middle(), "corridor_hit"}};
    for (const BodyRay& probe : rays) {
        if (centreOnly && &probe != &rays[0]) break;
        // Look over the object that occupies the goal, but not through a wall.
        const float rayHeight = centreOnly && navigation.goalOccupied ? body.high() : probe.height;
        const zVEC3 start(from.n[0] - dz*probe.side, from.n[1] + rayHeight, from.n[2] + dx*probe.side);
        const zVEC3 ray(dx*length, to.n[1] - from.n[1], dz*length);
        ++navigation.probes;
        if (!world->TraceRayNearestHit(start, ray, static_cast<zCVob*>(player), flags) ||
            !world->traceRayReport.foundHit) continue;
        const auto& hit = world->traceRayReport;
        // A usable closed door is handled on arrival. Walkable ground rising
        // into a ray is evaluated by the floor samples below.
        if (navigationDoorUsable(navigationClosedDoor(hit.foundVob), player)) continue;
        if (!hit.foundVob && std::abs(hit.foundPolyNormal.n[1]) >= body.minGroundNormalY) continue;
        return reject(probe.failure);
    }
    const int samples = std::max(1, static_cast<int>(std::ceil(length / 95.0f)));
    float lastHeight = 0.0f;
    if (!navigationGround(world, from, lastHeight, 30.0f)) return reject("start_ground_missing");
    const float originOffset = from.n[1] - lastHeight;
    if (originOffset < -35.0f || originOffset > 180.0f) return reject("origin_offset");
    for (int i = 1; i <= samples; ++i) {
        const float t = static_cast<float>(i) / samples;
        const zVEC3 sample(from.n[0] + (to.n[0]-from.n[0])*t,
            from.n[1] + (to.n[1]-from.n[1])*t, from.n[2] + (to.n[2]-from.n[2])*t);
        float height = 0;
        if (!navigationGround(world, sample, height, 30.0f)) return reject("ground_missing");
        const float delta = height - lastHeight;
        if (delta < -75.0f || delta > 65.0f ||
            std::abs(delta) > std::max(45.0f, length / samples * 1.15f)) return reject("ground_step");
        lastHeight = height;
    }
    if (grounded) *grounded = zVEC3(to.n[0], lastHeight + originOffset, to.n[2]);
    return true;
}

// A point can have valid ground and still be inside an object standing on it.
bool navigationPointOccupied(zCWorld* world, const zVEC3& point, const nav::BodyProfile& body) {
    float ground = 0.0f;
    if (!navigationGround(world, point, ground, 30.0f)) return false;
    ++navigation.probes;
    const zVEC3 start(point.n[0], point.n[1] + body.head, point.n[2]);
    if (!world->TraceRayNearestHit(start, zVEC3(0, ground - start.n[1] - 10.0f, 0), static_cast<zCVob*>(nullptr),
            zTRACERAY_VOB_IGNORE_NO_CD_DYN | zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED |
            zTRACERAY_VOB_IGNORE_CHARACTER) || !world->traceRayReport.foundHit) return false;
    return world->traceRayReport.foundVob && world->traceRayReport.foundIntersection.n[1] > ground + body.step;
}

zVEC3 navigationToward(const zVEC3& from, const zVEC3& to, float distance) {
    const float d = navigationHorizontal(from, to);
    if (d <= distance || d < 0.001f) return to;
    const float t = distance / d;
    return zVEC3(from.n[0] + (to.n[0]-from.n[0])*t,
        from.n[1] + (to.n[1]-from.n[1])*t, from.n[2] + (to.n[2]-from.n[2])*t);
}

void clearNavigationState() {
    // Cancelling while a door is being opened must not leave its input behind.
    if (!navigation.doorId.empty() && pendingVobInteraction.active &&
        pendingVobInteraction.targetVobId == navigation.doorId)
        pendingVobInteraction = PendingVobInteraction{};
    navigation = NavigationState{};
}

// Read live objects only on the game thread. Stored identities are used solely
// to match observations, never to dereference a pointer on a later frame.
void sampleNavigationObstacles(zCWorld* world, oCNpc* player, const zVEC3& position, std::uint64_t now) {
    auto& n = navigation;
    if (n.obstacleSampleTime && now - n.obstacleSampleTime < 300) return;
    const auto previous = std::move(n.obstacles);
    const auto elapsed = n.obstacleSampleTime ? now - n.obstacleSampleTime : 0;
    n.obstacles.clear();
    n.obstacleSampleTime = now;
    ++n.obstacleSamples;
    zCVob* target = n.targetId.empty() ? nullptr : resolveTrackedVobHandle(n.targetId, world);
    const auto& active = world->activeVobList;
    const int count = std::min(std::max(0, active.numInArray), 4096);
    for (int i = 0; i < count; ++i) {
        zCVob* vob = active[i];
        if (!vob || vob == player || vob == target || !classIsOrDerives(vob, oCNpc::classDef)) continue;
        // The engine lets characters walk through bodies on the ground.
        if (!vob->collDetectionDynamic || static_cast<oCNpc*>(vob)->IsDead()) continue;
        const zVEC3 p = vobPosition(vob);
        const float distance = navigationHorizontal(position, p);
        if (!std::isfinite(distance) || distance > 500.0f || std::abs(p.n[1] - position.n[1]) > 160.0f) continue;
        // Mean horizontal half extent. The axis-aligned box of an elongated
        // animal otherwise blocks passages that remain wide enough.
        const float extent = 0.25f * ((vob->bbox3D.maxs.n[0] - vob->bbox3D.mins.n[0]) +
            (vob->bbox3D.maxs.n[2] - vob->bbox3D.mins.n[2]));
        const float radius = std::isfinite(extent) && extent > 0.0f ? std::clamp(extent, 30.0f, 60.0f) : 60.0f;
        nav::MovingObstacle obstacle{reinterpret_cast<std::uintptr_t>(vob), navigationVec(p), {}, radius};
        if (elapsed >= 100 && elapsed <= 900) {
            for (const auto& old : previous) {
                if (old.identity != obstacle.identity) continue;
                const float scale = 1000.0f / static_cast<float>(elapsed);
                const float vx = (p.n[0] - old.position.x) * scale, vz = (p.n[2] - old.position.z) * scale;
                if (std::hypot(vx, vz) <= 500.0f) obstacle.velocity = {vx, 0, vz};
                break;
            }
        }
        if (n.obstacles.size() < 32) n.obstacles.push_back(obstacle);
        else {
            auto farthest = std::max_element(n.obstacles.begin(), n.obstacles.end(), [&](const auto& a, const auto& b) {
                return std::hypot(a.position.x-position.n[0], a.position.z-position.n[2]) <
                       std::hypot(b.position.x-position.n[0], b.position.z-position.n[2]);
            });
            if (distance < std::hypot(farthest->position.x-position.n[0], farthest->position.z-position.n[2]))
                *farthest = obstacle;
        }
    }
}

// Select a standing position, never the centre of a mob. The native position
// is preferred; some switches do not provide one until the player is close.
// Probe one alternative per update so collision queries stay off the frame budget.
void beginInteractionApproach(zCWorld* world, oCNpc* player, zCVob* vob, const zVEC3& position) {
    auto& n = navigation;
    n.interactionOrigin = vobPosition(vob);
    n.interactionGoalSet = false; n.interactionSearching = true;
    n.interactionCandidate = -1; n.interactionHasCandidate = false;
    zVEC3 native;
    if (static_cast<oCMobInter*>(vob)->GetFreePosition(player, native) &&
        navigationHorizontal(native, n.interactionOrigin) <= 200.0f &&
        std::abs(native.n[1] - position.n[1]) <= 180.0f) {
        bool rejected = false;
        for (const auto& p : n.rejectedInteractionGoals)
            if (navigationHorizontal(p, native) < 45.0f) rejected = true;
        if (!rejected) {
            n.goal = native; n.interactionGoalSet = true; n.interactionSearching = false;
        }
    }
    (void)world;
}

bool stepInteractionApproach(zCWorld* world, zCVob* vob, const zVEC3& position) {
    auto& n = navigation;
    // Sample three rings in front of, beside and behind the object.
    if (n.interactionCandidate < 0) n.interactionCandidate = 0;
    const int i = n.interactionCandidate++;
    if (i < 36) {
        const float radius = i < 12 ? 75.0f : (i < 24 ? 105.0f : 145.0f);
        const float angle = static_cast<float>(i % 12) * 0.5235987756f;
        const zVEC3 at = vob->GetAtVectorWorld(), right = vob->GetRightVectorWorld();
        const zVEC3 candidate(n.interactionOrigin.n[0] - radius * std::cos(angle) * at.n[0] + radius * std::sin(angle) * right.n[0],
            position.n[1], n.interactionOrigin.n[2] - radius * std::cos(angle) * at.n[2] + radius * std::sin(angle) * right.n[2]);
        float floor = 0, playerFloor = 0;
        if (navigationGround(world, position, playerFloor) && navigationGround(world, candidate, floor)) {
            const float offset = position.n[1] - playerFloor;
            zVEC3 goal(candidate.n[0], floor + offset, candidate.n[2]);
            bool rejected = offset < -35.0f || offset > 180.0f || std::abs(floor - playerFloor) > 180.0f ||
                std::abs(n.interactionOrigin.n[1] - floor) > 300.0f;
            for (const auto& p : n.rejectedInteractionGoals)
                if (navigationHorizontal(p, goal) < 45.0f) rejected = true;
            const float distance = navigationHorizontal(position, goal);
            if (!rejected && distance <= 650.0f) {
                const bool direct = distance < 1.0f || navigationSegment(world, position, goal);
                const float cost = distance + (direct ? 0.0f : 500.0f) +
                    (1.0f - std::cos(angle)) * 30.0f + radius * 0.15f;
                if (!n.interactionHasCandidate || cost < n.interactionCost) {
                    n.interactionHasCandidate = true; n.interactionCost = cost; n.interactionBest = goal;
                }
            }
        }
        return false;
    }
    n.interactionSearching = false;
    if (!n.interactionHasCandidate) return false;
    n.goal = n.interactionBest; n.interactionGoalSet = true;
    return true;
}

bool retryInteractionApproach(std::uint64_t now) {
    auto& n = navigation;
    if (!n.interactionTarget || !n.interactionGoalSet || n.interactionAttempts >= 3) return false;
    n.rejectedInteractionGoals.push_back(n.goal);
    ++n.interactionAttempts;
    n.interactionGoalSet = n.interactionSearching = false;
    n.readinessKnown = n.interactionReady = false;
    n.probing = n.detouring = false; n.local.reset(); n.localPath.clear(); n.localIndex = 0;
    n.motion.reset(); n.lastProgress = now; n.bestDistance = 0; n.nextTargetUpdate = 0;
    n.phase = "retrying_interaction_position";
    pendingPlayerControl.inputKey = pendingPlayerControl.secondaryInputKey = 0;
    return true;
}

// While moving, the control target is the current steering point. The result
// must describe the requested goal, whatever ended the movement.
void reportNavigationGoal() {
    if (navigation.active) pendingPlayerControl.targetPosition = navigation.goal;
}

// After its input is released the character can still slide or finish a step
// and leave the target tolerance. Walk back a bounded number of times; the
// final position is judged with the unchanged tolerance.
bool retryNavigationArrival(std::uint64_t now) {
    auto& n = navigation;
    if (!n.active || n.follow || n.interactionTarget || n.arrivalCorrections >= 2) return false;
    ++n.arrivalCorrections;
    n.probing = n.detouring = false; n.local.reset(); n.localPath.clear(); n.localIndex = 0;
    n.motion.reset(); n.lastProgress = now; n.bestDistance = 0; n.nextUpdate = 0;
    n.readinessKnown = n.interactionReady = false;
    n.phase = "correcting_arrival";
    pendingPlayerControl.inputKey = pendingPlayerControl.secondaryInputKey = 0;
    return true;
}

bool confirmNavigationInteraction(zCWorld* world, oCNpc* player) {
    auto& n = navigation;
    if (!world || !player || !n.interactionTarget || n.targetId.empty()) return false;
    zCVob* vob = resolveTrackedVobHandle(n.targetId, world);
    if (vob && classIsOrDerives(vob, oCMobInter::classDef)) {
        zVEC3 direction;
        if (unitHorizontalDirection(subVec(vobPosition(vob), vobPosition(player)), direction))
            player->SetHeadingAtWorld(direction);
    }
    n.readinessKnown = true;
    n.interactionReady = vob && classIsOrDerives(vob, oCMobInter::classDef) &&
        static_cast<oCMobInter*>(vob)->CanInteractWith(player) != 0;
    return n.interactionReady;
}


void appendNavigationResult(json& result) {
    result["navigation"] = {{"mode", navigation.mode}, {"phase", navigation.phase},
        {"goal", vec(navigation.goal)}, {"route_points", navigation.route.size()},
        {"route_index", navigation.routeIndex}, {"replans", navigation.replans},
        {"detours", navigation.detours}, {"geometry_probes", navigation.probes},
        {"local_expanded", navigation.localExpanded}, {"stall_detected", navigation.stallDetected},
        {"obstacle_samples", navigation.obstacleSamples}, {"avoidance_steps", navigation.avoidanceSteps},
        {"detour_loop_detected", navigation.detourLoopDetected},
        {"follow", navigation.follow}, {"interaction_ready", navigation.readinessKnown ?
            json(navigation.interactionReady) : json(nullptr)},
        {"doors_opened", navigation.doorsOpened}, {"obstacle_detours", navigation.obstacleDetours},
        {"goal_occupied", navigation.goalOccupied}, {"ledges_climbed", navigation.ledgesClimbed},
        {"arrival_corrections", navigation.arrivalCorrections}, {"passage", navigation.passage}};
    auto& samples = result["navigation"]["position_samples"] = json::array();
    if (!navigation.ledgeLog.empty()) result["navigation"]["rejected_ledges"] = navigation.ledgeLog;
    if (!navigation.lastGeometryFailure.empty())
        result["navigation"]["last_geometry_failure"] = {{"reason", navigation.lastGeometryFailure},
            {"from", vec(navigation.blockedFrom)}, {"to", vec(navigation.blockedTo)}};
    auto& traversal = result["navigation"]["observed_traversal_states"] = json::array();
    for (const int state : {devbridge::gameplay::kBsJump, devbridge::gameplay::kBsClimb,
                            devbridge::gameplay::kBsSwim, devbridge::gameplay::kBsDive}) {
        if (navigation.traversalStates & (1u << state))
            traversal.push_back(std::string(devbridge::gameplay::describeBodyState(state).name));
    }
    for (const auto& sample : navigation.samples)
        samples.push_back({{"elapsed_ms", sample.elapsed},
            {"position", {sample.position.x, sample.position.y, sample.position.z}},
            {"steering", {sample.steering.x, sample.steering.y, sample.steering.z}},
            {"heading", {sample.heading.x, sample.heading.y, sample.heading.z}},
            {"phase", sample.phase}, {"movement_requested", sample.movementRequested}});
    if (navigation.follower) {
        result["navigation"]["follow_walk_ms"] = navigation.follower->walkMs();
        result["navigation"]["follow_hold_ms"] = navigation.follower->holdMs();
        result["navigation"]["follow_transitions"] = navigation.follower->transitions();
        result["navigation"]["follow_in_band_ms"] = navigation.follower->inBandMs();
        result["navigation"]["follow_target_present_at_end"] = navigation.followTargetPresentAtEnd;
        result["navigation"]["follow_distance_at_end"] = navigation.followDistanceAtEnd >= 0.0f ?
            json(navigation.followDistanceAtEnd) : json(nullptr);
    }
}

bool buildNavigationGraphSlice() {
    // Waypoints are stable for the lifetime of the loaded WayNet. No pointers
    // are retained beyond the world/net identity check in processNavigationControl.
    const std::size_t end = std::min(navigation.graphIndex + 32, navigation.waypoints.size());
    for (; navigation.graphIndex < end; ++navigation.graphIndex) {
        const int index = static_cast<int>(navigation.graphIndex);
        zCWaypoint* current = navigation.waypoints[navigation.graphIndex];
        for (zCList<zCWay>* item = current->wayList.next; item; item = item->next) {
            zCWay* way = item->data;
            if (!way) continue;
            zCWaypoint* next = way->GetGoalWaypoint(current);
            const auto found = navigation.indices.find(next);
            if (found == navigation.indices.end()) continue;
            const double weight = way->cost > 0 ? static_cast<double>(way->cost) :
                distanceBetween(current->GetPositionWorld(), next->GetPositionWorld());
            navigation.graph.addEdge(index, found->second, weight);
        }
    }
    navigation.graphReady = navigation.graphIndex == navigation.waypoints.size();
    return navigation.graphReady;
}

void prepareNavigationGraph(zCWayNet* net) {
    if (!net) return;
    for (zCListSort<zCWaypoint>* item = net->wplist.next; item; item = item->next) {
        if (!item->data) continue;
        if (navigation.waypoints.size() >= 8192) fail("waynet_limit", "WayNet exceeds navigation limit");
        const int index = navigation.graph.addNode(navigationVec(item->data->GetPositionWorld()));
        navigation.indices.emplace(item->data, index);
        navigation.waypoints.push_back(item->data);
    }
}

std::vector<int> navigationConnectors(const nav::Graph& graph, const zVEC3& p, std::size_t limit = 6) {
    std::vector<std::pair<double, int>> candidates;
    for (int i = 0; i < graph.nodeCount(); ++i) {
        const auto& q = graph.positions[static_cast<std::size_t>(i)];
        if (std::abs(q.y - p.n[1]) > 160.0f) continue;
        const double d = nav::distance(q, navigationVec(p));
        if (d <= 1200.0) candidates.emplace_back(d, i);
    }
    const auto count = std::min(limit, candidates.size());
    std::partial_sort(candidates.begin(), candidates.begin() + count, candidates.end());
    std::vector<int> result;
    for (std::size_t i = 0; i < count; ++i) result.push_back(candidates[i].second);
    return result;
}

// WayNet positions are authored near the floor, while steering and arrival
// checks use the NPC model origin. Project only waypoints used by this request
// and only onto a nearby, verified floor.
zVEC3 navigationWaypointPosition(NavigationState& n, int index) {
    const auto cached = n.projectedWaypoints.find(index);
    if (cached != n.projectedWaypoints.end()) return cached->second;
    const auto& p = n.graph.positions[static_cast<std::size_t>(index)];
    zVEC3 result(p.x, p.y, p.z);
    float ground = 0.0f;
    if (n.playerOriginOffset >= 0.0f && navigationGround(n.world, result, ground))
        result.n[1] = nav::waypointOriginHeight(p.y, ground, n.playerOriginOffset, 0.0f);
    n.projectedWaypoints.emplace(index, result);
    return result;
}

// Check virtual connections separately from authored WayNet edges. A nearby
// waypoint may be on the other side of a wall. Spread checks across frames;
// an indirect link remains available when no direct connection exists.
bool checkNavigationLinks(NavigationState& n, const zVEC3& position) {
    if (n.linkProbesReady) return true;
    if (!n.linkProbesStarted) {
        n.linkProbesStarted = true;
        n.linkStart = position; n.linkGoal = n.goal;
        for (int node : navigationConnectors(n.graph, position))
            n.linkProbes.push_back({node, false});
        auto goals = navigationConnectors(n.graph, n.goal);
        if (n.explicitWaypoint) {
            const auto found = n.indices.find(n.explicitWaypoint);
            goals.clear();
            if (found != n.indices.end()) goals.push_back(found->second);
        }
        for (int node : goals) n.linkProbes.push_back({node, true});
    }
    if (n.linkProbeIndex < n.linkProbes.size()) {
        const auto probe = n.linkProbes[n.linkProbeIndex++];
        (probe.goalSide ? n.checkedGoals : n.checkedStarts).insert(probe.waypoint);
        const zVEC3 waypoint = navigationWaypointPosition(n, probe.waypoint);
        const zVEC3 from = probe.goalSide ? waypoint : n.linkStart;
        const zVEC3 to = probe.goalSide ? n.linkGoal : waypoint;
        const float length = navigationHorizontal(from, to);
        bool clear = true;
        if (length >= 1.0f && length <= 1200.0f) {
            const int pieces = static_cast<int>(std::ceil(length / 600.0f));
            zVEC3 a = from;
            for (int i = 1; i <= pieces && clear; ++i) {
                const float t = static_cast<float>(i) / pieces;
                zVEC3 b(from.n[0] + (to.n[0]-from.n[0])*t,
                        from.n[1] + (to.n[1]-from.n[1])*t,
                        from.n[2] + (to.n[2]-from.n[2])*t);
                if (i < pieces) {
                    float ground = 0.0f;
                    if (n.playerOriginOffset < 0.0f || !navigationGround(n.world, b, ground)) {
                        clear = false; break;
                    }
                    b.n[1] = ground + n.playerOriginOffset;
                }
                clear = navigationSegment(n.world, a, b);
                a = b;
            }
        } else if (length > 1200.0f) clear = false;
        if (!clear) (probe.goalSide ? n.indirectGoals : n.indirectStarts).insert(probe.waypoint);
        return false;
    }
    if (!n.linkProbesExpanded) {
        n.linkProbesExpanded = true;
        // The closest waypoints can all be behind the same wall. Inspect a
        // bounded wider set only when none of the first choices is directly
        // connected. Keep indirect links as a fallback for local detours.
        const bool startHasDirect = n.checkedStarts.size() > n.indirectStarts.size();
        const bool goalHasDirect = n.checkedGoals.size() > n.indirectGoals.size();
        if (!startHasDirect)
            for (int node : navigationConnectors(n.graph, n.linkStart, 24))
                if (!n.checkedStarts.count(node)) n.linkProbes.push_back({node, false});
        if (!goalHasDirect && !n.explicitWaypoint)
            for (int node : navigationConnectors(n.graph, n.linkGoal, 24))
                if (!n.checkedGoals.count(node)) n.linkProbes.push_back({node, true});
        if (n.linkProbeIndex < n.linkProbes.size()) return false;
    }
    n.linkProbesReady = true;
    return true;
}

void scheduleNavigationReplan(NavigationState& n, const char* failure) {
    n.linkProbes.clear(); n.indirectStarts.clear(); n.indirectGoals.clear();
    n.checkedStarts.clear(); n.checkedGoals.clear();
    n.linkProbeIndex = 0; n.linkProbesStarted = n.linkProbesReady = n.linkProbesExpanded = false;
    n.replanPending = true; n.planFailure = failure;
}

// A virtual connector is not a real WayNet edge. Exclude the endpoint that
// failed so the next plan cannot select the same inaccessible exit again.
void excludeFailedNavigationLink(NavigationState& n) {
    if (n.route.empty()) return;
    if (n.routeIndex == 0) {
        n.excludedStarts.insert(n.route.front());
    } else if (n.routeIndex < n.route.size()) {
        const int a = n.route[n.routeIndex - 1], b = n.route[n.routeIndex];
        n.options.blockedEdges.insert({a, b});
        n.options.blockedEdges.insert({b, a});
    } else {
        n.excludedGoals.insert(n.route.back());
    }
}

bool planNavigation(const zVEC3& position) {
    RuntimePerfScope timing(RuntimePerfMetric::NavigationGraph);
    // Virtual endpoints allow a choice of reachable graph entry/exit instead
    // of forcing the nearest waypoint. Local checks still validate movement.
    nav::Graph graph = navigation.graph;
    const bool sameStart = navigation.linkProbesReady && distanceBetween(position, navigation.linkStart) < 50.0f;
    const bool sameGoal = navigation.linkProbesReady && distanceBetween(navigation.goal, navigation.linkGoal) < 50.0f;
    auto starts = navigationConnectors(graph, position, sameStart ? 24 : 6);
    starts.erase(std::remove_if(starts.begin(), starts.end(), [](int node) {
        return navigation.excludedStarts.count(node) != 0;
    }), starts.end());
    if (sameStart)
        starts.erase(std::remove_if(starts.begin(), starts.end(), [](int node) {
            return !navigation.checkedStarts.count(node);
        }), starts.end());
    auto goals = navigationConnectors(graph, navigation.goal, sameGoal ? 24 : 6);
    if (navigation.explicitWaypoint) {
        const auto found = navigation.indices.find(navigation.explicitWaypoint);
        if (found == navigation.indices.end()) return false;
        goals = {found->second};
    }
    goals.erase(std::remove_if(goals.begin(), goals.end(), [](int node) {
        return navigation.excludedGoals.count(node) != 0;
    }), goals.end());
    if (sameGoal)
        goals.erase(std::remove_if(goals.begin(), goals.end(), [](int node) {
            return !navigation.checkedGoals.count(node);
        }), goals.end());
    if (starts.empty() || goals.empty()) return false;
    const int start = graph.addNode(navigationVec(position));
    const int goal = graph.addNode(navigationVec(navigation.goal));
    for (int node : starts) {
        const double penalty = sameStart && navigation.indirectStarts.count(node) ? 10000.0 : 0.0;
        graph.addEdge(start, node, nav::distance(graph.positions[node], graph.positions[start]) + penalty);
    }
    for (int node : goals) {
        const double penalty = sameGoal && navigation.indirectGoals.count(node) ? 10000.0 : 0.0;
        graph.addEdge(node, goal, nav::distance(graph.positions[node], graph.positions[goal]) + penalty);
    }
    const nav::Route result = nav::planRoute(graph, start, goal, navigation.options);
    if (!result.found) return false;
    navigation.route.clear();
    for (int node : result.nodes)
        if (node != start && node != goal) navigation.route.push_back(node);
    navigation.routeIndex = 0;
    navigation.plannedGoal = navigation.goal;
    navigation.probing = navigation.detouring = false;
    navigation.local.reset(); navigation.localPath.clear(); navigation.localIndex = 0;
    std::vector<nav::Vec3> points{navigationVec(position)};
    for (int node : navigation.route) points.push_back(navigation.graph.positions[static_cast<std::size_t>(node)]);
    points.push_back(navigationVec(navigation.goal));
    navigation.tracker = std::make_unique<nav::RouteTracker>(std::move(points), 95.0, 350.0, 2200);
    navigation.offRouteSince = 0;
    return true;
}

// A locked door explains a failed route better than a generic block.
const char* navigationBlockedReason(const NavigationState& n) {
    return n.lockedDoorMet ? "door_locked" : "navigation_blocked";
}

enum class DoorStep { None, Busy, Blocked };

// Opens an ordinary door with the same native interaction as vob_interact.
// Movement input is withheld by the player AI hook while it is pending.
DoorStep stepNavigationDoor(zCWorld* world, oCNpc* player, const zVEC3& position,
                            const zVEC3& steering, std::uint64_t now) {
    auto& n = navigation;
    auto& control = pendingPlayerControl;
    const auto settle = [&] { n.motion.reset(); n.lastProgress = now; n.bestDistance = 0; };
    const auto submit = [&](oCMobDoor* door) {
        PendingVobInteraction interaction;
        interaction.active = true;
        interaction.interactionId = control.id;
        interaction.targetVobId = n.doorId;
        interaction.targetName = vobNameUtf8(door);
        interaction.world = world; interaction.player = player; interaction.target = door;
        interaction.startedMs = now; interaction.resultDeadlineMs = now + 3000;
        interaction.initialMobState = door->GetState();
        interaction.initialMobStateTarget = door->state_target;
        interaction.initialPlayerBodyState = player->GetBodyState();
        interaction.initialNpcCount = door->npcsCurrent;
        interaction.initialInteractMob = player->GetInteractMob();
        interaction.initialInUseVob = door->inUseVob;
        player->SetFocusVob(door);
        pendingVobInteraction = interaction;
        n.doorSubmitted = now; ++n.doorAttempts;
    };
    const auto fail = [&](oCMobDoor* door, const char* state) {
        if (door) n.failedDoors.insert(door);
        n.passage["state"] = state;
        n.doorId.clear(); settle();
        return DoorStep::Blocked;
    };
    if (!n.doorId.empty()) {
        control.inputKey = control.secondaryInputKey = 0;
        zCVob* vob = resolveTrackedVobHandle(n.doorId, world);
        if (!vob || !classIsOrDerives(vob, oCMobDoor::classDef)) return fail(nullptr, "door_lost");
        auto* door = static_cast<oCMobDoor*>(vob);
        const bool busy = pendingVobInteraction.active || player->GetInteractMob() != nullptr;
        if (door->GetState() != 0 && !busy) {
            ++n.doorsOpened; n.passage["state"] = "opened";
            n.doorId.clear(); settle();
            return DoorStep::None;
        }
        if (now - n.doorSince >= 8000) return fail(door, "door_not_opened");
        if (!busy && now - n.doorSubmitted >= 2500) {
            if (n.doorAttempts >= 2) return fail(door, "door_not_opened");
            submit(door);
        }
        n.phase = "opening_door"; settle();
        return DoorStep::Busy;
    }
    const float length = std::min(navigationHorizontal(position, steering), 170.0f);
    if (length < 5.0f) return DoorStep::None;
    zVEC3 direction;
    if (!unitHorizontalDirection(subVec(steering, position), direction)) return DoorStep::None;
    ++n.probes;
    if (!world->TraceRayNearestHit(zVEC3(position.n[0], position.n[1] + n.body.middle(), position.n[2]),
            zVEC3(direction.n[0]*length, 0, direction.n[2]*length), static_cast<zCVob*>(player),
            zTRACERAY_VOB_IGNORE_NO_CD_DYN | zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED |
            zTRACERAY_VOB_IGNORE_CHARACTER) || !world->traceRayReport.foundHit) return DoorStep::None;
    oCMobDoor* door = navigationClosedDoor(world->traceRayReport.foundVob);
    if (!door || n.failedDoors.count(door)) return DoorStep::None;
    const zSTRING key = door->keyInstance;
    n.passage = {{"type", "door"}, {"vob_id", vobHandle(door)}, {"position", vec(vobPosition(door))},
        {"locked", door->locked != 0}, {"state", "closed"},
        {"required_key_instance", key.ToChar() && key.ToChar()[0] ?
            json(transcode(key.ToChar(), 1250, CP_UTF8)) : json(nullptr)}};
    if (!navigationDoorUsable(door, player)) {
        const bool permitted = bridgeSettings().configValid && bridgeSettings().allowWorldInteractions;
        n.lockedDoorMet = door->locked != 0;
        return fail(door, door->locked ? "door_locked" : permitted ? "door_not_usable" : "world_interactions_disabled");
    }
    if (!door->CanInteractWith(player)) return DoorStep::None;
    n.doorId = vobHandle(door); n.doorSince = now; n.doorAttempts = 0;
    control.inputKey = control.secondaryInputKey = 0;
    submit(door);
    n.phase = "opening_door"; settle();
    return DoorStep::Busy;
}

// The current path is not walkable. Try another graph route within the budget,
// otherwise report the block.
void abandonNavigationPath(std::uint64_t now) {
    auto& n = navigation;
    auto& control = pendingPlayerControl;
    excludeFailedNavigationLink(n);
    if (n.mode != "direct" && !n.graphFallback && n.net && n.replans < 3) {
        ++n.replans;
        scheduleNavigationReplan(n, navigationBlockedReason(n));
        if (n.waypoints.empty()) { prepareNavigationGraph(n.net); n.graphReady = false; }
        if (!n.waypoints.empty()) {
            control.inputKey = control.secondaryInputKey = 0;
            n.lastProgress = now; n.bestDistance = 0; return;
        }
    }
    if (retryInteractionApproach(now)) return;
    n.phase = "blocked"; control.targetPosition = n.goal;
    finishPlayerControl(false, navigationBlockedReason(n));
}

// Floor below a point given at floor level, including solid objects.
bool navigationFloorBelow(zCWorld* world, const nav::Vec3& at, float& height) {
    constexpr float above = 60.0f;
    ++navigation.probes;
    if (!world->TraceRayNearestHit(zVEC3(at.x, at.y + above, at.z),
            zVEC3(0, -above - nav::LedgeScan::maxRise - 20.0f, 0), static_cast<zCVob*>(nullptr),
            zTRACERAY_VOB_IGNORE_NO_CD_DYN | zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED |
            zTRACERAY_VOB_IGNORE_CHARACTER) || !world->traceRayReport.foundHit) return false;
    height = world->traceRayReport.foundIntersection.n[1];
    return std::isfinite(height);
}

bool nextNavigationLedge(std::uint64_t now) {
    auto& n = navigation;
    if (n.ledgePhase != NavigationState::LedgePhase::Searching && n.passage.is_object()) n.ledgeLog.push_back(n.passage);
    n.ledgePhase = NavigationState::LedgePhase::None;
    if (n.ledges.empty() || n.ledgeAttempts >= 4) return false;
    const nav::Ledge ledge = n.ledges.front();
    n.ledges.erase(n.ledges.begin());
    n.ledgeFoot = zVEC3(ledge.foot.x, ledge.foot.y + n.playerOriginOffset, ledge.foot.z);
    n.ledgeInward = n.ledgeScanInward = zVEC3(ledge.inward.x, 0, ledge.inward.z);
    n.ledgePhase = NavigationState::LedgePhase::Approach; n.ledgeSince = now;
    n.passage = {{"type", "ledge"}, {"position", vec(n.ledgeFoot)}, {"rise", ledge.rise}, {"state", "approaching"}};
    n.route.clear(); n.routeIndex = 0; n.tracker.reset(); n.offRouteSince = 0;
    n.probing = n.detouring = false; n.local.reset(); n.localPath.clear(); n.localIndex = 0;
    n.motion.reset(); n.lastProgress = now; n.bestDistance = 0;
    return true;
}

// Walking to the foot ended early. Close to the edge the engine may still
// offer the climb; otherwise the next proposed edge is used.
bool continueNavigationLedge(const zVEC3& position, std::uint64_t now) {
    auto& n = navigation;
    if (navigationHorizontal(position, n.ledgeFoot) <= 130.0f && std::abs(position.n[1] - n.ledgeFoot.n[1]) <= 90.0f) {
        n.ledgePhase = NavigationState::LedgePhase::Reach; n.ledgeSince = now;
        n.probing = n.detouring = false; n.local.reset(); n.localPath.clear(); n.localIndex = 0;
        n.motion.reset(); n.nextUpdate = now + 16;
        pendingPlayerControl.inputKey = pendingPlayerControl.secondaryInputKey = 0;
        return true;
    }
    n.passage["state"] = "not_reached";
    return nextNavigationLedge(now);
}

// The scan knows the edge only roughly. Face the wall itself.
void faceNavigationLedge(zCWorld* world, oCNpc* player, const zVEC3& position) {
    auto& n = navigation;
    ++n.probes;
    if (!world->TraceRayNearestHit(zVEC3(position.n[0], position.n[1] + n.body.low(), position.n[2]),
            zVEC3(n.ledgeInward.n[0]*180.0f, 0, n.ledgeInward.n[2]*180.0f), static_cast<zCVob*>(player),
            zTRACERAY_VOB_IGNORE_NO_CD_DYN | zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED |
            zTRACERAY_VOB_IGNORE_CHARACTER | zTRACERAY_POLY_NORMAL) || !world->traceRayReport.foundHit) return;
    const zVEC3 normal = world->traceRayReport.foundPolyNormal;
    zVEC3 flat;
    if (std::abs(normal.n[1]) > 0.7f || !unitHorizontalDirection(normal, flat)) return;
    const float along = flat.n[0]*n.ledgeInward.n[0] + flat.n[2]*n.ledgeInward.n[2];
    if (std::abs(along) < 0.6f) return;
    const float sign = along > 0.0f ? 1.0f : -1.0f;
    n.ledgeInward = zVEC3(flat.n[0]*sign, 0, flat.n[2]*sign);
}

// Look for a climbable edge only when walking failed and the goal is higher.
bool beginNavigationLedge(zCWorld* world, const zVEC3& position, std::uint64_t now) {
    auto& n = navigation;
    if (n.follow || !n.targetId.empty() || n.ledgeSearched || n.playerOriginOffset < 0.0f ||
        n.ledgePhase != NavigationState::LedgePhase::None) return false;
    const float rise = n.goal.n[1] - position.n[1];
    if (rise < 45.0f || rise > nav::LedgeScan::maxRise + 45.0f ||
        navigationHorizontal(position, n.goal) > 700.0f) return false;
    const auto feet = [&n](const zVEC3& p) { return nav::Vec3{p.n[0], p.n[1] - n.playerOriginOffset, p.n[2]}; };
    nav::Vec3 top = feet(n.goal), bottom = feet(position);
    float topHeight = 0, bottomHeight = 0;
    // A goal in the air or inside a wall has no floor to climb to.
    if (!navigationFloorBelow(world, top, topHeight) || std::abs(topHeight - top.y) > 60.0f ||
        !navigationFloorBelow(world, bottom, bottomHeight)) return false;
    top.y = topHeight; bottom.y = bottomHeight;
    n.ledgeSearched = true;
    n.ledgeScan = std::make_unique<nav::LedgeScan>(top, bottom);
    n.ledgePhase = NavigationState::LedgePhase::Searching;
    n.probing = n.detouring = false; n.local.reset(); n.localPath.clear(); n.localIndex = 0;
    n.motion.reset(); n.lastProgress = now; n.bestDistance = 0; n.nextUpdate = now + 16;
    pendingPlayerControl.inputKey = pendingPlayerControl.secondaryInputKey = 0;
    return true;
}

// Returns true while the ledge procedure owns the character.
bool stepNavigationLedge(zCWorld* world, oCNpc* player, const zVEC3& position, std::uint64_t now) {
    using Phase = NavigationState::LedgePhase;
    auto& n = navigation;
    auto& control = pendingPlayerControl;
    if (n.ledgePhase == Phase::None) return false;
    if (n.ledgePhase == Phase::Approach) {
        if (now - n.ledgeSince > 15000) {
            if (!continueNavigationLedge(position, now)) abandonNavigationPath(now);
            return true;
        }
        if (navigationHorizontal(position, n.ledgeFoot) > 30.0f) return false;
        n.ledgePhase = Phase::Reach; n.ledgeSince = now;
        n.probing = n.detouring = false; n.local.reset(); n.localPath.clear(); n.localIndex = 0;
    }
    control.inputKey = control.secondaryInputKey = 0;
    n.motion.reset(); n.lastProgress = now; n.bestDistance = 0; n.nextUpdate = now + 40;
    const auto next = [&] {
        control.nativeJump = control.nativeJumpSubmitted = false;
        if (!nextNavigationLedge(now)) abandonNavigationPath(now);
        return true;
    };
    oCAniCtrl_Human* controller = player->GetAnictrl();
    if (!controller) return next();
    switch (n.ledgePhase) {
    case Phase::Searching:
        n.phase = "finding_ledge"; n.nextUpdate = now + 16;
        if (!n.ledgeScan->step([world](const nav::Vec3& at, float& height) {
                return navigationFloorBelow(world, at, height); }, 8)) return true;
        n.ledges = n.ledgeScan->best(); n.ledgeScan.reset();
        if (n.ledges.empty()) n.passage = {{"type", "ledge"}, {"state", "not_found"}};
        return next();
    case Phase::Reach: {
        n.phase = "approaching_ledge";
        // Uneven rock can give a misleading normal; fall back to the scan.
        n.ledgeInward = n.ledgeScanInward;
        if (now - n.ledgeSince < 1300) faceNavigationLedge(world, player, position);
        zVEC3 facing;
        const bool aligned = unitHorizontalDirection(player->GetAtVectorWorld(), facing) &&
            facing.n[0]*n.ledgeInward.n[0] + facing.n[2]*n.ledgeInward.n[2] > 0.97f;
        if (aligned && controller->CanJumpLedge() > 0) {
            n.ledgePhase = Phase::Ready; n.ledgeSince = now; return true;
        }
        if (now - n.ledgeSince > 2500 || navigationHorizontal(position, n.ledgeFoot) > 170.0f) {
            n.passage["state"] = "not_offered"; return next();
        }
        n.steer = zVEC3(position.n[0] + n.ledgeInward.n[0]*300.0f, position.n[1],
            position.n[2] + n.ledgeInward.n[2]*300.0f);
        control.targetPosition = n.steer;
        control.inputKey = GAME_UP; control.secondaryInputKey = heroIsSneaking(control.player) ? 0 : GAME_SLOW;
        return true;
    }
    case Phase::Ready: {
        // The engine climbs only from a standing position.
        n.phase = "approaching_ledge";
        if (now - n.ledgeSince < 350) return true;
        const int kind = controller->CanJumpLedge();
        if (kind <= 0) { n.passage["state"] = "not_offered"; return next(); }
        control.nativeJump = true; control.nativeJumpSubmitted = false;
        control.targetPosition = position;
        ++n.ledgeAttempts;
        n.ledgeStart = position; n.ledgeLastHeight = position.n[1];
        n.ledgePhase = Phase::Jump; n.ledgeSince = now;
        n.passage["position"] = vec(position); n.passage["ledge_kind"] = kind; n.passage["state"] = "climbing";
        return true;
    }
    case Phase::Jump: {
        n.phase = "climbing_ledge";
        const int state = player->GetBodyState() & devbridge::gameplay::kBsOnlyState;
        const bool airborne = state == devbridge::gameplay::kBsJump || state == devbridge::gameplay::kBsClimb ||
            state == devbridge::gameplay::kBsFall;
        const float gained = position.n[1] - n.ledgeStart.n[1];
        const bool still = std::abs(position.n[1] - n.ledgeLastHeight) < 2.0f;
        n.ledgeLastHeight = position.n[1];
        const auto elapsed = now - n.ledgeSince;
        if (control.nativeJumpSubmitted && elapsed >= 600 && !airborne && still) {
            if (gained >= 35.0f) {
                control.nativeJump = control.nativeJumpSubmitted = false;
                ++n.ledgesClimbed; n.ledgePhase = Phase::None; n.ledges.clear();
                n.ledgeSearched = n.ledgesClimbed >= 3;
                n.passage["state"] = "climbed"; n.passage["height_gained"] = gained;
                return true;
            }
            if (elapsed >= 1500) { n.passage["state"] = "not_climbed"; return next(); }
        }
        if (elapsed >= 5000) { n.passage["state"] = "not_climbed"; return next(); }
        return true;
    }
    default: return next();
    }
}

void beginNavigationControl(const json& request, const std::string& id, zCWorld* world) {
    const auto& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowPlayerControl)
        fail("capability_disabled", "player control is disabled in local configuration");
    if (!world || !ogame) fail("world_not_ready", "no world is currently loaded");
    if (pendingPlayerControl.active || navigation.active || pendingCombatController.active ||
        pendingCombatAction.active || pendingDialogueAdvance.active || pendingNpcInteraction.active ||
        pendingVobInteraction.active) fail("operation_busy", "another controller is active");
    oCNpc* player = ogame->GetSelfPlayerVob();
    if (!player || player->IsDead() || player->IsUnconscious())
        fail("player_unavailable", "player is unavailable");
    if (player->IsMovLock())
        fail("player_movement_locked", "an open window, document or dialogue holds the hero; close it first (see container_state and document_state)");
    const int targets = static_cast<int>(request.contains("target")) +
        static_cast<int>(request.contains("waypoint")) + static_cast<int>(request.contains("vob_id"));
    if (targets != 1) fail("invalid_request", "provide exactly one of target, waypoint, or vob_id");
    NavigationState state;
    state.active = true; state.world = world; state.net = world->wayNet;
    state.worldGeneration = vobHandleRegistry.worldGeneration;
    const zVEC3 initialPlayerPosition = vobPosition(player);
    if (player->human_ai) {
        float angle = player->human_ai->config.zMV_MAX_GROUND_ANGLE_WALK;
        float step = player->human_ai->config.zMV_STEP_HEIGHT;
        zCCollisionObject* collision = player->GetCollisionObject();
        if (collision && collision->GetCollObjClass() == zCCollObjectCharacter::S_GetCollObjClass()) {
            const auto& config = static_cast<zCCollObjectCharacter*>(collision)->m_oConfig;
            angle = config.m_fMaxGroundAngleWalk; step = config.m_fStepHeight;
        }
        state.body = nav::bodyProfile(initialPlayerPosition.n[1], player->human_ai->feetY,
            player->human_ai->headY, step, angle);
    }
    float initialGround = 0.0f;
    if (navigationGround(world, initialPlayerPosition, initialGround)) {
        const float offset = initialPlayerPosition.n[1] - initialGround;
        if (offset >= 0.0f && offset <= 180.0f) state.playerOriginOffset = offset;
    }
    if (request.contains("mode") && !request["mode"].is_string())
        fail("invalid_request", "mode must be a string");
    state.mode = request.value("mode", std::string("auto"));
    if (state.mode != "auto" && state.mode != "direct" && state.mode != "waynet")
        fail("invalid_request", "mode must be auto, direct, or waynet");
    if (request.contains("follow") && !request["follow"].is_boolean())
        fail("invalid_request", "follow must be boolean");
    state.follow = request.value("follow", false);
    if (request.contains("target")) state.goal = readVec(request.at("target"));
    else if (request.contains("waypoint")) {
        if (!request["waypoint"].is_string() || !state.net) fail("invalid_request", "invalid waypoint");
        const auto name = request["waypoint"].get<std::string>();
        if (name.empty() || name.size() > 128 || name.find('\0') != std::string::npos)
            fail("invalid_request", "invalid waypoint name");
        const auto encoded = transcode(name, CP_UTF8, 1250);
        zCWaypoint* wp = state.net->GetWaypoint(zSTRING(encoded.c_str()));
        if (!wp) fail("waypoint_not_found", "waypoint was not found");
        state.explicitWaypoint = wp;
        state.goal = wp->GetPositionWorld();
        // A waypoint is normally close to the floor while the NPC origin is
        // above it. Compare in the same coordinate system, without projecting
        // onto a distant floor or guessing when either ray misses.
        const zVEC3 playerPosition = vobPosition(player);
        float waypointGround = 0.0f, playerGround = 0.0f;
        if (navigationGround(world, state.goal, waypointGround) &&
            navigationGround(world, playerPosition, playerGround)) {
            state.goal.n[1] = nav::waypointOriginHeight(state.goal.n[1], waypointGround,
                playerPosition.n[1], playerGround);
        }
    } else {
        if (!request["vob_id"].is_string()) fail("invalid_request", "vob_id must be a string");
        state.targetId = request["vob_id"].get<std::string>();
        zCVob* vob = resolveVobHandleFresh(state.targetId, world);
        if (!vob) fail("stale_vob", "target is unavailable");
        if (state.follow && !classIsOrDerives(vob, oCNpc::classDef))
            fail("invalid_request", "follow requires an NPC");
        if (vob == player) fail("invalid_request", "the player cannot be the navigation target");
        state.interactionTarget = classIsOrDerives(vob, oCMobInter::classDef);
        state.goal = vobPosition(vob);
    }
    if (state.follow && state.targetId.empty()) fail("invalid_request", "follow requires vob_id");
    if (state.targetId.empty()) state.goalOccupied = navigationPointOccupied(world, state.goal, state.body);
    const int duration = boundedRequestInt(request, "duration_ms", state.follow ? 30000 : 120000, 1000, 175000);
    const float tolerance = boundedRequestFloat(request, "tolerance", state.follow ? 250.0f : 90.0f, 30.0f, 600.0f);
    if (state.follow) {
        const float maximum = boundedRequestFloat(request, "follow_start_distance", 450.0f, tolerance + 20.0f, 1200.0f);
        state.follower = std::make_unique<nav::FollowController>(nav::FollowConfig{tolerance, maximum, 1000});
    }
    if (state.mode == "waynet" && !state.net) fail("waynet_unavailable", "WayNet is unavailable");
    const float graphThreshold = state.targetId.empty() ? 900.0f : 2000.0f;
    const bool needGraph = state.mode == "waynet" ||
        (state.mode == "auto" && navigationHorizontal(vobPosition(player), state.goal) > graphThreshold && state.net);
    if (needGraph) {
        for (zCListSort<zCWaypoint>* item = state.net->wplist.next; item; item = item->next) {
            if (!item->data) continue;
            if (state.waypoints.size() >= 8192) fail("waynet_limit", "WayNet exceeds navigation limit");
            const int index = state.graph.addNode(navigationVec(item->data->GetPositionWorld()));
            state.indices.emplace(item->data, index);
            state.waypoints.push_back(item->data);
        }
    } else state.graphReady = true;
    json control = {{"target", vec(state.goal)}, {"duration_ms", 30000}, {"tolerance", tolerance}};
    if (request.contains("sneak")) control["sneak"] = request["sneak"];
    beginPlayerControl(control, id, "player_navigate", world, true);
    restorePlayerInput();
    pendingPlayerControl.inputKey = pendingPlayerControl.secondaryInputKey = 0;
    pendingPlayerControl.endMs = pendingPlayerControl.startMs + duration;
    state.followUntil = pendingPlayerControl.endMs;
    navigation = std::move(state);
}

void processNavigationControl() {
    if (!navigation.active || !pendingPlayerControl.active) return;
    RuntimePerfScope timing(RuntimePerfMetric::NavigationTick);
    auto& n = navigation;
    auto& control = pendingPlayerControl;
    zCWorld* world = currentWorld();
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    if (!world || world != n.world || n.worldGeneration != vobHandleRegistry.worldGeneration ||
        world->wayNet != n.net || !player || player != control.player) {
        finishPlayerControl(false, "world_changed"); return;
    }
    if (dialogueIsActive(&oCInformationManager::GetInformationManager())) {
        finishPlayerControl(false, "dialogue_started"); return;
    }
    const std::uint64_t now = unixTimeMs();
    if (now >= control.endMs) {
        control.targetPosition = n.goal;
        if (n.follow) {
            // follow_completed only says that the time has passed. State where the target is now.
            zCVob* const target = resolveTrackedVobHandle(n.targetId, world);
            n.followTargetPresentAtEnd = target != nullptr;
            n.followDistanceAtEnd = target ? distanceBetween(vobPosition(player), vobPosition(target)) : -1.0f;
        }
        finishPlayerControl(n.follow, n.follow ? "follow_completed" : "movement_timeout"); return;
    }
    if (now < n.nextUpdate) return;
    RuntimePerfScope updateTiming(RuntimePerfMetric::NavigationUpdate);
    // Build the graph in bounded slices on successive frames, so a long route
    // does not wait a full steering interval between every slice.
    const bool buildingGraph = !n.waypoints.empty() && (!n.graphReady || !n.linkProbesReady);
    n.nextUpdate = now + ((n.probing || buildingGraph) ? 16 : 120);
    const zVEC3 position = vobPosition(player);
    const int bodyState = player->GetBodyState() & devbridge::gameplay::kBsOnlyState;
    if (bodyState >= 0 && bodyState <= devbridge::gameplay::kBsClimb)
        n.traversalStates |= 1u << bodyState;
    if (now >= n.nextSample && n.samples.size() < 100) {
        n.samples.push_back({now - control.startMs, navigationVec(position), navigationVec(n.steer),
            navigationVec(player->GetAtVectorWorld()), n.phase, control.inputKey != 0});
        n.nextSample = now + 2000;
    }
    if (!n.targetId.empty() && now >= n.nextTargetUpdate) {
        n.nextTargetUpdate = now + 500;
        zCVob* vob = resolveTrackedVobHandle(n.targetId, world);
        if (!vob) { finishPlayerControl(false, "target_lost"); return; }
        const zVEC3 target = vobPosition(vob);
        if (classIsOrDerives(vob, oCMobInter::classDef)) {
            if ((n.interactionGoalSet || n.interactionSearching) && navigationHorizontal(target, n.interactionOrigin) > 50.0f) {
                n.interactionGoalSet = n.interactionSearching = false;
                n.rejectedInteractionGoals.clear(); n.interactionAttempts = 0;
            }
            if (!n.interactionGoalSet && !n.interactionSearching) {
                n.goal = target;
                if (navigationHorizontal(position, target) <= 300.0f)
                    beginInteractionApproach(world, player, vob, position);
            }
        } else if (!n.follow && classIsOrDerives(vob, oCNpc::classDef)) {
            n.goal = target;
            // Approach a talking distance without trying to walk through the NPC.
            const float distance = navigationHorizontal(position, n.goal);
            if (distance > 160.0f) {
                const float f = 150.0f / distance;
                n.goal = zVEC3(n.goal.n[0] + (position.n[0]-n.goal.n[0])*f, n.goal.n[1],
                    n.goal.n[2] + (position.n[2]-n.goal.n[2])*f);
            } else n.goal = position;
        } else n.goal = target;
        // A moving target can leave a local detour behind while it is being
        // searched or followed. Discard that detour before steering to it.
        if ((n.probing || n.detouring) && navigationHorizontal(n.localDestination, n.goal) > 220.0f) {
            n.probing = n.detouring = false; n.local.reset(); n.localPath.clear(); n.localIndex = 0;
            n.lastProgress = now; n.bestDistance = 0;
        }
    }
    if (n.interactionSearching) {
        control.inputKey = control.secondaryInputKey = 0;
        n.phase = "finding_interaction_position";
        zCVob* vob = resolveTrackedVobHandle(n.targetId, world);
        if (!vob || !classIsOrDerives(vob, oCMobInter::classDef)) {
            finishPlayerControl(false, "target_lost"); return;
        }
        stepInteractionApproach(world, vob, position);
        if (!n.interactionSearching && !n.interactionGoalSet) {
            finishPlayerControl(false, "interaction_unavailable"); return;
        }
        n.nextUpdate = now + 16;
        n.lastProgress = now; n.bestDistance = 0;
        return;
    }
    if (stepNavigationLedge(world, player, position, now)) return;
    const bool approachingLedge = n.ledgePhase == NavigationState::LedgePhase::Approach;
    const float goalDistance = distanceBetween(position, n.goal);
    if (!n.follow && !approachingLedge && navigationHorizontal(position, n.goal) < 20.0f &&
        std::abs(position.n[1] - n.goal.n[1]) > std::max(180.0f, control.tolerance)) {
        if (beginNavigationLedge(world, position, now)) return;
        finishPlayerControl(false, "vertical_target_unreachable"); return;
    }
    if (n.follow && n.follower) {
        const nav::FollowAction action = n.follower->decide(now, true, goalDistance);
        if (action == nav::FollowAction::Hold) {
            n.motion.reset();
            n.phase = "follow_hold"; control.inputKey = control.secondaryInputKey = 0;
            n.lastProgress = now; n.bestDistance = 0; n.probing = n.detouring = false;
            n.local.reset(); n.localPath.clear(); n.localIndex = 0;
            return;
        }
    } else if ((!n.interactionTarget || n.interactionGoalSet) && goalDistance <= control.tolerance &&
               (goalDistance < 20.0f || navigationSegment(world, position, n.goal, nullptr, nullptr, true))) {
        if (!n.targetId.empty()) {
            zCVob* vob = resolveTrackedVobHandle(n.targetId, world);
            zVEC3 direction;
            if (vob && unitHorizontalDirection(subVec(vobPosition(vob), position), direction))
                player->SetHeadingAtWorld(direction);
            if (vob && classIsOrDerives(vob, oCMobInter::classDef)) {
                // Stop first. The movement hook otherwise keeps steering toward
                // the standing position while the engine is checking focus.
                n.phase = "arrived"; control.targetPosition = n.goal;
                finishPlayerControl(true, "interaction_ready"); return;
            } else if (vob && classIsOrDerives(vob, oCNpc::classDef)) {
                auto* npc = static_cast<oCNpc*>(vob);
                n.readinessKnown = true;
                n.interactionReady = npc->CanBeTalkedTo() && npc->CanTalk() && player->FreeLineOfSight(npc);
            }
        }
        n.phase = "arrived"; control.targetPosition = n.goal;
        finishPlayerControl(true, n.interactionTarget ? "interaction_ready" : "target_reached"); return;
    }
    if (!n.waypoints.empty() && !n.graphReady) {
        n.phase = "building_graph"; control.inputKey = control.secondaryInputKey = 0;
        if (!buildNavigationGraphSlice()) return;
    }
    if (!n.waypoints.empty() && n.graphReady && !n.linkProbesReady) {
        n.phase = "checking_connections"; control.inputKey = control.secondaryInputKey = 0;
        if (!checkNavigationLinks(n, position)) return;
        if (!planNavigation(position)) {
            if (n.replanPending) {
                finishPlayerControl(false, n.planFailure.c_str()); return;
            }
            if (n.mode != "auto") { finishPlayerControl(false, "no_graph_route"); return; }
            n.graphFallback = true; n.plannedGoal = n.goal;
            n.route.clear(); n.routeIndex = 0; n.tracker.reset();
        }
        if (n.replanPending) { n.motion.reset(); n.phase = "replanned"; }
        n.replanPending = false; n.planFailure.clear();
        n.lastProgress = now; n.bestDistance = 0;
    } else if (n.graphReady && !n.graphFallback && !n.waypoints.empty() && (n.follow || !n.targetId.empty()) &&
               distanceBetween(n.plannedGoal, n.goal) > 600.0f) {
        if (n.replans >= 3) {
            finishPlayerControl(false, "replan_failed"); return;
        }
        ++n.replans; scheduleNavigationReplan(n, "replan_failed");
        control.inputKey = control.secondaryInputKey = 0; return;
    }
    if (n.tracker && !n.probing && !n.detouring) {
        // Steering may skip a corner once the next point is directly walkable. The tracker follows
        // the same shortcut, otherwise a correct walk is later reported as a route deviation.
        n.tracker->advanceTo(static_cast<int>(n.routeIndex) + 1, navigationVec(position));
        const auto progress = n.tracker->observe(now, navigationVec(position));
        if (progress.status == nav::ProgressStatus::OffRoute) {
            if (!n.offRouteSince) n.offRouteSince = now;
            if (now - n.offRouteSince >= 1500) {
                control.inputKey = control.secondaryInputKey = 0;
                if (n.replans >= 3) {
                    finishPlayerControl(false, "route_deviation"); return;
                }
                ++n.replans; scheduleNavigationReplan(n, "route_deviation");
                return;
            }
        } else n.offRouteSince = 0;
    }
    while (n.routeIndex < n.route.size()) {
        const zVEC3 waypoint = navigationWaypointPosition(n, n.route[n.routeIndex]);
        if (distanceBetween(position, waypoint) > 95.0f) break;
        ++n.routeIndex; n.detouring = n.probing = false; n.lastProgress = now; n.bestDistance = 0;
        n.local.reset(); n.localPath.clear(); n.localIndex = 0;
    }
    if (!n.probing && !n.detouring && n.routeIndex + 1 < n.route.size()) {
        const zVEC3 next = navigationWaypointPosition(n, n.route[n.routeIndex + 1]);
        const float d = navigationHorizontal(position, next);
        if (d >= 20.0f && d <= 650.0f && std::abs(position.n[1] - next.n[1]) < 100.0f &&
            navigationSegment(world, position, next)) {
            ++n.routeIndex; n.lastProgress = now; n.bestDistance = 0;
        }
    }
    zVEC3 destination = approachingLedge ? n.ledgeFoot : n.goal;
    if (n.routeIndex < n.route.size()) {
        destination = navigationWaypointPosition(n, n.route[n.routeIndex]);
    }
    while (n.detouring && n.localIndex < n.localPath.size() &&
           navigationHorizontal(position, n.detour) < 25.0f &&
           std::abs(position.n[1] - n.detour.n[1]) < 90.0f) {
        ++n.localIndex; n.lastProgress = now; n.bestDistance = 0;
        if (n.localIndex == n.localPath.size()) {
            n.detouring = false; n.localPath.clear(); n.localIndex = 0;
        } else {
            const auto& p = n.localPath[n.localIndex];
            n.detour = zVEC3(p.x, p.y, p.z);
        }
    }
    zVEC3 steering = n.detouring ? n.detour : destination;
    if (!n.detouring) n.detourAvoidsObstacles = false;
    if (!n.probing) {
        const DoorStep door = stepNavigationDoor(world, player, position, steering, now);
        if (door == DoorStep::Busy) return;
        if (door == DoorStep::Blocked) {
            control.inputKey = control.secondaryInputKey = 0;
            n.detouring = false; n.localPath.clear(); n.localIndex = 0;
            excludeFailedNavigationLink(n);
            if (n.mode != "direct" && !n.graphFallback && !n.waypoints.empty() && n.replans < 3) {
                ++n.replans; scheduleNavigationReplan(n, navigationBlockedReason(n)); return;
            }
            if (n.lockedDoorMet) {
                n.phase = "blocked"; control.targetPosition = n.goal;
                finishPlayerControl(false, "door_locked"); return;
            }
        }
    }
    const auto standing = [](const nav::MovingObstacle& o) { return std::hypot(o.velocity.x, o.velocity.z) < 40.0f; };
    nav::AvoidanceDecision avoidance{navigationVec(steering)};
    bool obstacleDetour = false;
    if (!n.probing) {
        RuntimePerfScope timing(RuntimePerfMetric::NavigationObstacles);
        sampleNavigationObstacles(world, player, position, now);
        // A detour planned around standing characters already keeps clear of
        // them. Reacting to the same characters again would undo it.
        std::vector<nav::MovingObstacle> moving;
        if (n.detourAvoidsObstacles)
            std::remove_copy_if(n.obstacles.begin(), n.obstacles.end(), std::back_inserter(moving), standing);
        avoidance = nav::avoidMovingObstacles(navigationVec(position), navigationVec(steering),
            n.detourAvoidsObstacles ? moving : n.obstacles, n.avoidanceSide);
    }
    if (avoidance.waiting) {
        // Give a passing character time to leave, then plan around a standing one.
        if (!n.obstacleWaitSince) n.obstacleWaitSince = now;
        control.inputKey = control.secondaryInputKey = 0;
        n.phase = "waiting_for_obstacle"; n.motion.reset();
        if (now - n.obstacleWaitSince < 1500) return;
        if (n.obstacleDetours < 3) {
            ++n.obstacleDetours; obstacleDetour = true;
        } else {
            if (now - n.obstacleWaitSince >= 2500) {
                control.targetPosition = n.goal;
                finishPlayerControl(false, "dynamic_obstacle");
            }
            return;
        }
    }
    n.obstacleWaitSince = 0;
    if (avoidance.deviating) {
        steering = zVEC3(avoidance.steering.x, avoidance.steering.y, avoidance.steering.z);
        n.avoidanceSide = avoidance.side; ++n.avoidanceSteps;
    } else n.avoidanceSide = 0;
    const float distance = navigationHorizontal(position, steering);
    if (n.bestDistance == 0 || distance < n.bestDistance - 12.0f) {
        n.bestDistance = distance; n.lastProgress = now;
    }
    const bool stuck = n.lastProgress && now - n.lastProgress > 2200;
    const zVEC3 shortGoal = navigationToward(position, steering, 220.0f);
    // The local planner already checked every edge of a detour. Rechecking
    // the same edge from the moving character's slightly different position
    // can discard it before the engine advances even one frame. Commit to
    // that edge until reached or physical progress stops.
    const char* segmentFailure = nullptr;
    // On an authored WayNet edge only missing physical progress is a block.
    const bool authored = !n.detouring && !avoidance.deviating && n.routeIndex > 0 && n.routeIndex < n.route.size() &&
        nav::onAuthoredEdge(navigationVec(position),
            navigationVec(navigationWaypointPosition(n, n.route[n.routeIndex - 1])), navigationVec(destination));
    const bool clear = !obstacleDetour && (n.probing || n.detouring || authored || distance < 1.0f ||
        navigationSegment(world, position, shortGoal, nullptr, &segmentFailure));
    if (!clear && segmentFailure) {
        n.lastGeometryFailure = segmentFailure; n.blockedFrom = position; n.blockedTo = shortGoal;
    }
    if ((!clear || stuck) && !n.probing) {
        n.probing = true; n.detouring = false;
        n.localPath.clear(); n.localIndex = 0;
        n.localDestination = n.goal;
        zVEC3 localGoal = navigationToward(position, destination, 1000.0f);
        float ground = 0, originGround = 0;
        if (navigationGround(world, localGoal, ground) && navigationGround(world, position, originGround))
            localGoal.n[1] = ground + position.n[1] - originGround;
        // An occupied goal is reached from beside it, still within the tolerance.
        const bool besideGoal = n.goalOccupied && navigationHorizontal(localGoal, n.goal) < 1.0f;
        n.local = std::make_unique<nav::LocalPlanner>(navigationVec(position),
            navigationVec(besideGoal ? n.goal : localGoal), besideGoal ? control.tolerance - 4.0 : 0.0);
        n.nextUpdate = now + 16;
        n.phase = "evaluating_detour";
    }
    if (n.probing) {
        control.inputKey = control.secondaryInputKey = 0;
        RuntimePerfScope timing(RuntimePerfMetric::NavigationLocal);
        const auto status = n.local->step([world, &n, &standing](const nav::Vec3& a, const nav::Vec3& b, nav::Vec3& end) {
            zVEC3 grounded;
            for (const auto& obstacle : n.obstacles)
                if (standing(obstacle) && !nav::clearsObstacle(a, b, obstacle.position, obstacle.radius + 40.0)) return false;
            if (!navigationSegment(world, zVEC3(a.x, a.y, a.z), zVEC3(b.x, b.y, b.z), &grounded)) return false;
            end = navigationVec(grounded); return true;
        }, 4);
        if (status == nav::LocalPlanner::Status::Searching) return;
        n.localExpanded += n.local->expanded();
        n.probing = false;
        bool usableDetour = status == nav::LocalPlanner::Status::Found && n.detours < 12 && !n.local->path().empty();
        if (usableDetour && !n.detourHistory.accept(navigationVec(position), navigationVec(destination))) {
            n.detourLoopDetected = true;
            usableDetour = false;
        }
        if (usableDetour) {
            n.localPath = n.local->path(); n.localIndex = 0;
            const auto& p = n.localPath.front(); n.detour = zVEC3(p.x, p.y, p.z);
            n.local.reset(); n.detouring = true; ++n.detours;
            n.detourAvoidsObstacles = true;
            n.phase = "detour"; n.lastProgress = now; n.bestDistance = 0;
            return;
        }
        n.local.reset();
        if (approachingLedge ? continueNavigationLedge(position, now) : beginNavigationLedge(world, position, now)) return;
        abandonNavigationPath(now); return;
    }
    // Steering targets and replans can change while the player remains fixed.
    // Do not let those changes reset the physical movement deadline.
    if (n.motion.stalled(now, navigationVec(position))) {
        n.stallDetected = true;
        if (approachingLedge ? continueNavigationLedge(position, now) : beginNavigationLedge(world, position, now)) return;
        // Short automatic routes start without a graph. If their local path
        // proves unwalkable, build WayNet before deciding there is no route.
        if (n.mode == "auto" && n.net && n.waypoints.empty() && n.replans < 3) {
            prepareNavigationGraph(n.net);
            if (!n.waypoints.empty()) {
                ++n.replans; n.graphReady = false; n.graphFallback = false;
                n.motion.reset(); n.lastProgress = now; n.bestDistance = 0;
                control.inputKey = control.secondaryInputKey = 0; n.phase = "replanned";
                return;
            }
        }
        // A graph edge or virtual connector can be physically blocked. Exclude
        // the failed link and try another route within the existing budget.
        if (n.mode != "direct" && n.graphReady && !n.graphFallback &&
            !n.route.empty() && n.replans < 3) {
            excludeFailedNavigationLink(n);
            ++n.replans;
            scheduleNavigationReplan(n, navigationBlockedReason(n));
            control.inputKey = control.secondaryInputKey = 0;
            n.lastProgress = now; n.bestDistance = 0; return;
        }
        if (retryInteractionApproach(now)) return;
        n.phase = "blocked";
        control.targetPosition = n.goal;
        finishPlayerControl(false, navigationBlockedReason(n)); return;
    }
    n.phase = avoidance.deviating ? "avoiding_obstacle" :
        (n.detouring ? "detour" : (n.routeIndex < n.route.size() ? "waynet" : "direct"));
    n.steer = steering;
    control.targetPosition = steering;
    control.inputKey = GAME_UP;
    // The slow key would end a lasting sneak mode.
    control.secondaryInputKey = heroIsSneaking(control.player) ? 0 : GAME_SLOW;
}
