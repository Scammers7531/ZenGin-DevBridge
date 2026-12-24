#pragma once

#include "navigation/RoutePlanner.hpp"
#include <cstdint>
#include <vector>

namespace devbridge::navigation {

// Immutable observations from the current world, in engine units and seconds.
struct MovingObstacle {
    std::uintptr_t identity = 0;
    Vec3 position{}, velocity{};
    float radius = 65.0f;
};

struct AvoidanceDecision {
    Vec3 steering{};
    int side = 0;
    bool deviating = false;
    bool waiting = false;
};

// Short-horizon planar steering. Geometry must still be checked by the caller.
AvoidanceDecision avoidMovingObstacles(Vec3 position, Vec3 destination,
    const std::vector<MovingObstacle>& obstacles, int previousSide);

} // namespace devbridge::navigation
