#include "navigation/LocalPlanner.hpp"
#include "navigation/NavigationCoordinates.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace devbridge::navigation;
static void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
static bool clearSegment(const Vec3& a, const Vec3& b, Vec3& end, bool wall) {
    for (int i = 0; i <= 30; ++i) {
        const float t = i / 30.0f;
        const float x = a.x + (b.x-a.x)*t, z = a.z + (b.z-a.z)*t;
        if (wall ? (x >= 130 && x <= 240) : (x >= 130 && x <= 240 && std::abs(z) < 120))
            return false;
    }
    end = {b.x, 0, b.z};
    return true;
}
int main() {
    check(std::abs(waypointOriginHeight(5955.16f, 5897.41f, 6003.29f, 5897.41f)
        - 6003.29f) < 0.02f, "waypoint uses player origin height");
    check(waypointOriginHeight(500, 300, 100, 0) == 500, "distant floor unchanged");
    check(waypointOriginHeight(50, 0, 250, 0) == 50, "invalid player offset unchanged");
    check(waypointOriginHeight(50, 0, 100, 0) == 100, "ground-relative projection");
    for (bool wall : {false, true}) {
        LocalPlanner planner({0,0,0}, {400,0,0});
        auto status = LocalPlanner::Status::Searching;
        int ticks = 0;
        while (status == LocalPlanner::Status::Searching && ++ticks < 3000) {
            int calls = 0;
            status = planner.step([&](const Vec3& a, const Vec3& b, Vec3& end) {
                ++calls; return clearSegment(a,b,end,wall);
            }, 2);
            check(calls <= 2, "per-step probe budget");
        }
        check(ticks < 3000 && planner.expanded() <= 320, "bounded search");
        if (wall) check(status == LocalPlanner::Status::Exhausted, "sealed wall");
        else {
            check(status == LocalPlanner::Status::Found && !planner.path().empty(), "detour found");
            Vec3 previous{0,0,0}, end;
            for (const Vec3& point : planner.path()) {
                check(clearSegment(previous, point, end, false), "verified path segment");
                previous = point;
            }
            check(std::abs(previous.x-400) < 1, "goal reached");
        }
    }
    std::cout << "LocalPlanner: PASS\n";
}
