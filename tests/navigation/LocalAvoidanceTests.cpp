#include "navigation/LocalAvoidance.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace devbridge::navigation;
static void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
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
    std::cout << "LocalAvoidance: PASS\n";
}
