#include "navigation/RoutePlanner.hpp"

#include <cmath>
#include <string>
#include <cstdio>

using namespace devbridge::navigation;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}

// 0 -- 1 -- 2 -- 5   (short, 3 edges of 10)
// 0 -- 3 -- 4 -- 5   (longer, edges of 15)
// 6 isolated
Graph diamond() {
    Graph g;
    for (int i = 0; i < 7; ++i) g.addNode(Vec3{static_cast<float>(i * 10), 0.0f, 0.0f});
    g.addUndirectedEdge(0, 1, 10); g.addUndirectedEdge(1, 2, 10); g.addUndirectedEdge(2, 5, 10);
    g.addUndirectedEdge(0, 3, 15); g.addUndirectedEdge(3, 4, 15); g.addUndirectedEdge(4, 5, 15);
    return g;
}

void testShortest() {
    const Graph g = diamond();
    const Route r = planRoute(g, 0, 5);
    check(r.found && r.cost == 30.0 && r.nodes == std::vector<int>({0, 1, 2, 5}), "shortest route");
    check(planRoute(g, 0, 6).found == false, "isolated node unreachable");
    const Route same = planRoute(g, 3, 3);
    check(same.found && same.nodes.size() == 1 && same.cost == 0.0, "start equals goal");
    check(!planRoute(g, -1, 2).found && !planRoute(g, 0, 99).found, "invalid indices");
}

void testBlocking() {
    const Graph g = diamond();
    PlanOptions o; o.blockedNodes.insert(1);
    Route r = planRoute(g, 0, 5, o);
    check(r.found && r.nodes == std::vector<int>({0, 3, 4, 5}) && r.cost == 45.0, "blocked node reroutes");
    PlanOptions e; e.blockedEdges.insert({2, 5});
    r = planRoute(g, 0, 5, e);
    check(r.found && r.nodes.back() == 5 && r.cost == 45.0, "blocked directed edge reroutes");
    PlanOptions both; both.blockedNodes = {1, 4};
    check(!planRoute(g, 0, 5, both).found, "no route when every path blocked");
    PlanOptions endpoints; endpoints.blockedNodes = {0, 5};
    check(planRoute(g, 0, 5, endpoints).found, "start and goal are never blocked");
}

void testDirected() {
    Graph g;
    g.addNode({}); g.addNode({1, 0, 0});
    g.addEdge(0, 1, 5);
    check(planRoute(g, 0, 1).found, "forward edge");
    check(!planRoute(g, 1, 0).found, "directed graph has no reverse edge");
    g.addEdge(0, 1, -3); g.addEdge(0, 1, std::nan(""));
    check(g.adjacency[0].size() == 1, "invalid weights ignored");
}

void testTruncation() {
    Graph g;
    for (int i = 0; i < 50; ++i) g.addNode({static_cast<float>(i), 0, 0});
    for (int i = 0; i + 1 < 50; ++i) g.addUndirectedEdge(i, i + 1, 1);
    PlanOptions o; o.maxExpanded = 10;
    const Route r = planRoute(g, 0, 49, o);
    check(!r.found && r.truncated, "expansion limit truncates search");
    check(planRoute(g, 0, 49).found, "no limit finds route");
}

void testAlternatives() {
    const Graph g = diamond();
    const auto routes = planAlternatives(g, 0, 5, 3);
    check(routes.size() == 2, "diamond has exactly two distinct routes");
    check(routes[0].nodes == std::vector<int>({0, 1, 2, 5}) && routes[1].nodes == std::vector<int>({0, 3, 4, 5}), "alternatives ordered");
    check(routes[1].cost == 45.0, "alternative reports real cost, not penalised cost");
    check(routeOverlap(routes[0], routes[1]) == 0.0, "disjoint routes do not overlap");
    check(routeOverlap(routes[0], routes[0]) == 1.0, "route overlaps itself fully");
    check(planAlternatives(g, 0, 6, 3).empty(), "unreachable goal has no alternatives");
    check(planAlternatives(g, 0, 5, 1).size() == 1, "count 1 returns shortest only");
    check(planAlternatives(g, 2, 2, 3).size() == 1, "start equals goal yields one trivial route");
}

void testTracker() {
    std::vector<Vec3> pts = {{0, 0, 0}, {100, 0, 0}, {200, 0, 0}};
    RouteTracker t(pts, 20.0, 60.0, 3000, 10.0);
    ProgressUpdate u = t.observe(0, {0, 0, 0});
    check(u.status == ProgressStatus::Advancing && u.nextIndex == 1, "start advancing");
    u = t.observe(500, {50, 0, 0});
    check(u.status == ProgressStatus::Advancing && std::fabs(u.distanceToNext - 50.0) < 1e-6, "distance to next");
    u = t.observe(1000, {95, 0, 0});
    check(u.nextIndex == 2, "waypoint reached advances index");
    u = t.observe(1500, {200, 0, 0});
    check(u.status == ProgressStatus::Reached && t.reached(), "final waypoint reached");
    check(t.observe(2000, {500, 0, 0}).status == ProgressStatus::Reached, "stays reached");

    RouteTracker off(pts, 20.0, 60.0, 3000, 10.0);
    off.observe(0, {0, 0, 0});
    u = off.observe(100, {50, 200, 0});
    check(u.status == ProgressStatus::OffRoute && u.distanceFromRoute > 60.0, "far from segment is off route");

    RouteTracker stuck(pts, 20.0, 60.0, 3000, 10.0);
    stuck.observe(0, {0, 0, 0});
    stuck.observe(1000, {30, 0, 0});
    u = stuck.observe(3999, {32, 0, 0});
    check(u.status == ProgressStatus::Advancing, "not stuck before limit");
    u = stuck.observe(4000, {33, 0, 0});
    check(u.status == ProgressStatus::Stuck && u.segmentFrom == 0 && u.segmentTo == 1, "stuck after limit with segment");

    // A shortcut taken by steering must not look like a deviation from the skipped corner.
    const std::vector<Vec3> corner = {{0, 0, 0}, {500, 0, 0}, {500, 0, 500}, {500, 0, 900}};
    RouteTracker lagging(corner, 20.0, 60.0, 3000, 10.0);
    lagging.observe(0, {0, 0, 0});
    check(lagging.observe(100, {350, 0, 200}).status == ProgressStatus::OffRoute, "unreported shortcut leaves the corridor");
    RouteTracker shortcut(corner, 20.0, 60.0, 3000, 10.0);
    shortcut.observe(0, {0, 0, 0});
    shortcut.advanceTo(2, {200, 0, 0});
    u = shortcut.observe(100, {350, 0, 250});
    check(u.status == ProgressStatus::Advancing && u.nextIndex == 2, "reported shortcut stays on the route");
    check(shortcut.observe(200, {200, 0, 400}).status == ProgressStatus::OffRoute, "real deviation after a shortcut is detected");
    shortcut.advanceTo(1, {0, 0, 0});
    check(shortcut.nextIndex() == 2, "shortcut never moves backwards");
    shortcut.advanceTo(9, {0, 0, 0});
    check(shortcut.nextIndex() == 2, "shortcut past the end is ignored");

    RouteTracker skip(pts, 20.0, 60.0, 3000, 10.0);
    skip.observe(0, {0, 0, 0});
    u = skip.observe(100, {198, 0, 0});
    check(u.status != ProgressStatus::Reached && u.nextIndex == 1, "do not skip unvisited segments");

    RouteTracker tiny({{0, 0, 0}}, 20.0, 60.0, 1000);
    check(tiny.reached(), "single point route is already reached");
    check(std::fabs(distanceToSegment({5, 5, 0}, {0, 0, 0}, {10, 0, 0}) - 5.0) < 1e-9, "segment distance");
    check(std::fabs(distanceToSegment({-5, 0, 0}, {0, 0, 0}, {10, 0, 0}) - 5.0) < 1e-9, "segment distance clamps to endpoint");
    check(std::fabs(distanceToSegment({3, 4, 0}, {0, 0, 0}, {0, 0, 0}) - 5.0) < 1e-9, "degenerate segment");
}
}  // namespace

int main() {
    testShortest(); testBlocking(); testDirected(); testTruncation(); testAlternatives(); testTracker();
    // Teren przed postacią.
    check(classifyTerrain(120, 5, true) == TerrainClass::Flat, "terrain: flat");
    check(classifyTerrain(120, -10, true) == TerrainClass::Flat, "terrain: slightly down is flat");
    check(classifyTerrain(50, 40, true) == TerrainClass::Step, "terrain: short climb is a step");
    check(classifyTerrain(200, 80, true) == TerrainClass::GentleSlope, "terrain: 22 degrees is gentle");
    check(classifyTerrain(100, 140, true) == TerrainClass::SteepSlope, "terrain: 54 degrees is steep");
    check(classifyTerrain(120, -300, true) == TerrainClass::Drop, "terrain: large fall is a drop");
    check(classifyTerrain(120, 0, false) == TerrainClass::Drop, "terrain: no ground in range is a drop");
    check(classifyTerrain(0, 10, true) == TerrainClass::Unknown, "terrain: zero horizontal distance is unknown");
    check(classifyTerrain(100, std::nan(""), true) == TerrainClass::Unknown, "terrain: NaN is unknown");
    check(std::fabs(slopeDegrees(100, 100) - 45.0) < 1e-6, "slope: 45 degrees");
    check(slopeDegrees(0, 10) == 0.0, "slope: guards zero horizontal");
    check(std::string(toString(TerrainClass::SteepSlope)) == "steep_slope", "terrain names");
    std::printf("RoutePlanner tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
