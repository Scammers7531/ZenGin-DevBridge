#include "navigation/LocalAvoidance.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace devbridge::navigation {
namespace {
constexpr float speed = 230.0f, horizon = 0.85f, bodyRadius = 45.0f;
constexpr float pi = 3.14159265358979323846f;
bool finite(Vec3 p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
}

AvoidanceDecision avoidMovingObstacles(Vec3 position, Vec3 destination,
    const std::vector<MovingObstacle>& obstacles, int previousSide) {
    AvoidanceDecision result{destination};
    if (!finite(position) || !finite(destination)) return result;
    const float dx = destination.x - position.x, dz = destination.z - position.z;
    const float length = std::hypot(dx, dz);
    if (length < 1.0f) return result;
    const float ux = dx / length, uz = dz / length;
    // At most a small, caller-bounded number of observations is expected.
    // Test relative motion, including crossing paths, over the same horizon.
    auto clearance = [&](float vx, float vz) {
        float margin = std::numeric_limits<float>::infinity();
        for (const auto& obstacle : obstacles) {
            if (!finite(obstacle.position) || !finite(obstacle.velocity) ||
                !std::isfinite(obstacle.radius) || obstacle.radius < 0 ||
                std::abs(obstacle.position.y - position.y) > 160.0f) continue;
            const float rx = obstacle.position.x - position.x;
            const float rz = obstacle.position.z - position.z;
            const float rvx = obstacle.velocity.x - vx, rvz = obstacle.velocity.z - vz;
            const float vv = rvx*rvx + rvz*rvz;
            const float radius = bodyRadius + obstacle.radius;
            const float initial = std::hypot(rx, rz) - radius;
            // A shallow initial overlap cannot be eliminated by steering in
            // place. Permit a direction only if separation increases from the
            // first instant and the bodies clear the margin within the horizon.
            if (initial < 0.0f && initial >= -50.0f && rx*rvx + rz*rvz > 0.0f) {
                const float endMargin = std::hypot(rx + rvx*horizon, rz + rvz*horizon) - radius;
                if (endMargin >= 12.0f) continue;
            }
            const float t = vv > 0.01f ? std::clamp(-(rx*rvx + rz*rvz)/vv, 0.0f, horizon) : 0.0f;
            const float separation = std::hypot(rx + rvx*t, rz + rvz*t);
            margin = std::min(margin, separation - radius);
        }
        return margin;
    };
    const float actualSpeed = std::min(speed, length / horizon);
    if (clearance(ux*actualSpeed, uz*actualSpeed) >= 12.0f) return result;

    static constexpr int angles[] = {30, -30, 55, -55, 80, -80, 110, -110};
    float best = -std::numeric_limits<float>::infinity();
    for (int angle : angles) {
        const float radians = angle * pi / 180.0f;
        const float c = std::cos(radians), s = std::sin(radians);
        const float vx = ux*c - uz*s, vz = ux*s + uz*c;
        const float margin = clearance(vx*speed, vz*speed);
        // The per-obstacle check above already permits a verified escape
        // from an actual shallow overlap. Never waive another obstacle's
        // clearance just because a slower trajectory improves its margin.
        if (margin < 12.0f) continue;
        const int side = angle > 0 ? 1 : -1;
        const float score = c*100.0f + std::min(margin, 80.0f)*0.35f +
            (side == previousSide ? 12.0f : 0.0f);
        if (score <= best) continue;
        best = score;
        const float fraction = std::min(length, 190.0f) / length;
        result = {{position.x + vx*std::min(length, 190.0f), position.y + (destination.y-position.y)*fraction,
                   position.z + vz*std::min(length, 190.0f)}, side, true, false};
    }
    if (!result.deviating) result.waiting = true;
    return result;
}

} // namespace devbridge::navigation
