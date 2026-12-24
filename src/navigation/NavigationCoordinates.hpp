#pragma once
#include "navigation/RoutePlanner.hpp"
#include <algorithm>
#include <cmath>

namespace devbridge::navigation {
// Waypoints are authored near the floor; NPC positions use the model origin.
// Only project onto a floor close to the authored waypoint and preserve the
// player's observed origin height. Unknown or implausible hits stay unchanged.
inline float waypointOriginHeight(float waypointY, float waypointGroundY,
                                  float playerY, float playerGroundY) {
    const float waypointOffset = waypointY - waypointGroundY;
    const float playerOffset = playerY - playerGroundY;
    if (!std::isfinite(waypointY) || !std::isfinite(waypointGroundY) ||
        !std::isfinite(playerY) || !std::isfinite(playerGroundY) ||
        waypointOffset < -35.0f || waypointOffset > 75.0f ||
        playerOffset < 0.0f || playerOffset > 180.0f) return waypointY;
    return waypointGroundY + playerOffset;
}

// Body dimensions relative to the model origin, which lies near the pelvis
// and not at the feet. Values come from the engine; the defaults describe the
// standard human model and are used when a reading is missing or implausible.
struct BodyProfile {
    float feet = 98.0f;              // origin to feet, positive downwards
    float head = 66.0f;              // origin to top of the head
    float step = 60.0f;              // highest step the engine climbs
    float minGroundNormalY = 0.64f;  // cosine of the steepest walkable slope

    // Heights relative to the origin at which a body ray can meet an obstacle.
    // Anything below the lowest ray is a step the engine walks over.
    float low() const { return -feet + step + 8.0f; }
    float middle() const { return std::max(low(), -feet + (feet + head) * 0.55f); }
    float high() const { return std::max(middle(), head - 8.0f); }
};

inline BodyProfile bodyProfile(float originY, float feetY, float headY,
                               float stepHeight, float maxGroundAngleRadians) {
    BodyProfile body;
    const float feet = originY - feetY, head = headY - originY;
    if (std::isfinite(feet) && feet >= 40.0f && feet <= 180.0f) body.feet = feet;
    if (std::isfinite(head) && head >= 20.0f && head <= 180.0f) body.head = head;
    if (std::isfinite(stepHeight) && stepHeight >= 10.0f && stepHeight <= 100.0f) body.step = stepHeight;
    if (std::isfinite(maxGroundAngleRadians) && maxGroundAngleRadians >= 0.2f && maxGroundAngleRadians <= 1.4f)
        body.minGroundNormalY = std::cos(maxGroundAngleRadians);
    return body;
}

// The world author laid WayNet edges for NPCs of this body size. An approximate
// probe must not veto such an edge while the player is on it.
inline bool onAuthoredEdge(const Vec3& position, const Vec3& from, const Vec3& to, double corridor = 110.0) {
    const Vec3 flat{position.x, 0, position.z};
    if (position.y < std::min(from.y, to.y) - 200.0f || position.y > std::max(from.y, to.y) + 200.0f) return false;
    return distanceToSegment(flat, {from.x, 0, from.z}, {to.x, 0, to.z}) <= corridor;
}

// Keep a planned step clear of a standing obstacle. A step that starts inside
// the margin is accepted only when it leaves the obstacle.
inline bool clearsObstacle(const Vec3& from, const Vec3& to, const Vec3& obstacle, double clearance) {
    if (std::abs(obstacle.y - from.y) > 160.0f) return true;
    const Vec3 a{from.x, 0, from.z}, b{to.x, 0, to.z}, o{obstacle.x, 0, obstacle.z};
    if (distanceToSegment(o, a, b) >= clearance) return true;
    const double start = distance(a, o);
    return start < clearance && distance(b, o) > start + 1.0;
}
} // namespace devbridge::navigation
