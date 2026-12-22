#include "navigation/LocalAvoidance.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace devbridge::navigation;
static void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << "\n";
        throw std::runtime_error(message);
    }
}
// Independent closest-approach calculation over the 0.85 s horizon.
static float sweptMargin(Vec3 start, Vec3 steering, const MovingObstacle& obstacle) {
    const float dx = steering.x-start.x, dz = steering.z-start.z;
    const float length = std::hypot(dx,dz);
    if (length < 0.001f) return -10000.0f;
    const float speed = 230.0f;
    const float vx = obstacle.velocity.x-dx/length*speed, vz = obstacle.velocity.z-dz/length*speed;
    const float rx = obstacle.position.x-start.x, rz = obstacle.position.z-start.z;
    const float vv = vx*vx+vz*vz;
    const float t = vv > 0.01f ? std::clamp(-(rx*vx+rz*vz)/vv,0.0f,0.85f) : 0.0f;
    return std::hypot(rx+vx*t,rz+vz*t)-45.0f-obstacle.radius;
}
int main() {
    const Vec3 start{0,0,0}, goal{600,0,0};
    auto decide = [&](std::vector<MovingObstacle> obstacles, int side = 0) {
        return avoidMovingObstacles(start, goal, obstacles, side);
    };
    check(!decide({}).deviating, "clear path");
    check(!decide({{1,{100,250,0},{},60}}).deviating, "different floor");
    check(!decide({{1,{-200,0,0},{-100,0,0},60}}).deviating, "moving away behind");
    const auto left = decide({{1,{160,0,0},{},60}}, 1);
    const auto right = decide({{1,{160,0,0},{},60}}, -1);
    check(left.deviating && right.deviating && left.side == 1 && right.side == -1, "side hysteresis");
    const auto crossing = decide({{2,{150,0,180},{0,0,-230},60}});
    check(crossing.deviating || crossing.waiting, "predict crossing");
    const auto blocked = decide({{1,{20,0,0},{},60}});
    check(blocked.waiting, "overlap waits safely");
    const auto leaving = decide({{1,{-60,0,0},{},60}});
    check(!leaving.waiting && !leaving.deviating, "leave shallow overlap safely");
    const auto entering = decide({{1,{60,0,0},{},60}});
    check(entering.waiting || entering.deviating, "do not drive into overlap");
    const auto invalid = decide({{1,{NAN,0,0},{},60}});
    check(!invalid.deviating && !invalid.waiting, "ignore invalid observations");
    const MovingObstacle offset{1,{130,0,-30},{},60};
    const auto offsetDecision = decide({offset});
    check(offsetDecision.deviating && !offsetDecision.waiting, "safe offset route exists");
    check(sweptMargin(start, offsetDecision.steering, offset) >= 12.0f,
        "non-overlapping obstacle must retain clearance throughout the trajectory");
    const float angle = std::atan2(offsetDecision.steering.z,offsetDecision.steering.x)*180.0f/3.14159265f;
    check(std::abs(angle-55.0f) < 1.0f, "safe 55 degree direction");
    const MovingObstacle overlap{2,{-60,0,0},{},60};
    check(!decide({overlap}).waiting, "escape an existing shallow overlap");
    const MovingObstacle moving{3,{130,0,-30},{-30,0,20},60};
    const auto movingDecision = decide({moving});
    check(movingDecision.waiting || sweptMargin(start,movingDecision.steering,moving) >= 12.0f,
        "moving obstacle trajectory clearance");
    const auto reverse = avoidMovingObstacles(start,{-600,0,0},{{4,{-130,0,30},{},60}},0);
    check(reverse.deviating && sweptMargin(start,reverse.steering,{4,{-130,0,30},{},60}) >= 12.0f,
        "reversed direction clearance");
    const auto close = avoidMovingObstacles(start,{0,0,0},{offset},0);
    check(!close.deviating && !close.waiting, "zero length");
    const auto deep = decide({{5,{1,0,0},{},60}});
    check(deep.waiting, "deep overlap cannot use shallow escape exception");
    check(decide({{6,{-110,0,0},{},60}}).waiting, "positive initial gap is not overlap");
    check(decide({{7,{-105,0,0},{},60}}).waiting, "touching is not overlap");
    check(!decide({{8,{-104,0,0},{},60}}).waiting, "shallow overlap can escape");
    const auto multiple = decide({overlap,offset});
    check(multiple.waiting || sweptMargin(start,multiple.steering,offset) >= 12.0f,
        "escaping one obstacle cannot waive another obstacle's clearance");
    std::cout << "LocalAvoidance: PASS\n";
}
