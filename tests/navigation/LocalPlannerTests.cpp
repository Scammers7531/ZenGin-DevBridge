#include "navigation/LocalPlanner.hpp"
#include "navigation/Ledge.hpp"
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
    // Measured in game: origin 5090.94, feet 4993.26, head 5157.23, step 60, slope 50 degrees.
    const BodyProfile body = bodyProfile(5090.94f, 4993.26f, 5157.23f, 60.0f, 0.8727f);
    check(std::abs(body.feet - 97.68f) < 0.1f && std::abs(body.head - 66.29f) < 0.1f, "measured body");
    for (const float ray : {body.low(), body.middle(), body.high()})
        check(ray > -body.feet + body.step && ray < body.head, "every ray meets the body above step height");
    check(body.low() < body.middle() && body.middle() < body.high(), "ray order");
    check(std::abs(body.minGroundNormalY - 0.6428f) < 0.001f, "walkable slope");
    const BodyProfile fallback = bodyProfile(100, NAN, 5000, -1, 9);
    check(fallback.feet == 98.0f && fallback.head == 66.0f && fallback.step == 60.0f, "implausible readings ignored");
    check(onAuthoredEdge({50,90,60}, {0,100,0}, {400,100,0}), "on edge");
    check(!onAuthoredEdge({50,90,160}, {0,100,0}, {400,100,0}), "left the edge");
    check(!onAuthoredEdge({50,500,0}, {0,100,0}, {400,100,0}), "other floor");
    check(!clearsObstacle({0,0,0}, {90,0,0}, {90,0,20}, 90), "step into obstacle");
    check(clearsObstacle({0,0,0}, {90,0,0}, {90,400,20}, 90), "obstacle on another floor");
    check(clearsObstacle({0,0,0}, {-90,0,0}, {50,0,0}, 90), "leave overlap");
    check(!clearsObstacle({0,0,0}, {90,0,0}, {50,0,0}, 90), "do not cross while overlapping");
    // A stump of radius 60 occupies the goal: only a cell beside it is reachable.
    const auto stump = [](const Vec3& a, const Vec3& b, Vec3& end) {
        end = b;
        return distanceToSegment({500, 0, 0}, a, b) > 60.0;
    };
    for (const double arrival : {0.0, 86.0}) {
        LocalPlanner search({0,0,0}, {500,0,0}, arrival);
        auto state = search.step(stump, 4);
        for (int i = 0; i < 5000 && state == LocalPlanner::Status::Searching; ++i) state = search.step(stump, 4);
        check((state == LocalPlanner::Status::Found) == (arrival > 0.0), "occupied goal");
        if (arrival > 0.0) check(distance(search.path().back(), {500,0,0}) <= arrival, "arrives within tolerance");
    }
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
    // A platform 180 above the ground: the scan proposes its edges, facing inwards.
    const auto platform = [](const Vec3& at, float& height) {
        height = std::abs(at.x) <= 130.0f && std::abs(at.z) <= 130.0f ? 180.0f : 0.0f;
        return height <= at.y + 60.0f;
    };
    LedgeScan scan({0, 180, 0}, {-400, 0, 0});
    int ledgeSteps = 0;
    while (!scan.step(platform, 6) && ++ledgeSteps < 100) {}
    const auto ledges = scan.best();
    check(!ledges.empty() && ledges.size() <= 4 && ledgeSteps < 100, "ledge found in bounded steps");
    check(ledges.front().foot.x < -130 && std::abs(ledges.front().foot.y) < 1, "nearest side first, at the lower floor");
    check(ledges.front().inward.x > 0.9f && std::abs(ledges.front().rise - 180) < 1, "faces the platform");
    for (const float drop : {30.0f, 500.0f}) {
        LedgeScan none({0, drop, 0}, {-400, 0, 0});
        const auto edge = [drop](const Vec3& at, float& height) {
            height = std::abs(at.x) <= 130.0f && std::abs(at.z) <= 130.0f ? drop : 0.0f; return true;
        };
        while (!none.step(edge, 6)) {}
        check(none.best().empty(), "a step or a cliff is not a ledge");
    }
    std::cout << "LocalPlanner: PASS\n";
}
