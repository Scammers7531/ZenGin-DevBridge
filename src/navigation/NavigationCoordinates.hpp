#pragma once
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
} // namespace devbridge::navigation
